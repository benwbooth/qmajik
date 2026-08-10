//! GPU presentation for the native indexed-framebuffer game.
//!
//! Gameplay still renders its recovered EGA pixels into a CPU framebuffer.
//! This module uploads damaged RGBA rectangles and performs only composition:
//! nearest-neighbour map scaling, fixed-size status/message panels, and black
//! letterboxing. Keeping that boundary small makes a future perspective mode
//! possible without coupling dungeon rules to a particular graphics API.

use std::borrow::Cow;

use bytemuck::{Pod, Zeroable};
use sdl2::rect::Rect;
use wgpu::util::DeviceExt;

const MAXIMUM_BLIT_COUNT: usize = 3;
const VERTICES_PER_BLIT: usize = 6;

fn preferred_present_mode(modes: &[wgpu::PresentMode]) -> Option<wgpu::PresentMode> {
    // Mailbox retains synchronization without making the gameplay thread wait
    // for the previous FIFO image during a burst of high-resolution camera
    // events. FIFO is universally supported and remains the safe fallback.
    modes
        .iter()
        .copied()
        .find(|mode| *mode == wgpu::PresentMode::Mailbox)
        .or_else(|| {
            modes
                .iter()
                .copied()
                .find(|mode| *mode == wgpu::PresentMode::Fifo)
        })
        .or_else(|| modes.first().copied())
}

/// One source-frame rectangle copied into a physical output rectangle.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct GpuBlit {
    pub(crate) source: Rect,
    pub(crate) destination: Rect,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Pod, Zeroable)]
struct BlitVertex {
    position: [f32; 2],
    texture_coordinate: [f32; 2],
}

/// Persistent wgpu surface and nearest-neighbour framebuffer compositor.
pub(crate) struct WgpuPresenter {
    // Drop the surface before the instance which created it.
    surface: wgpu::Surface<'static>,
    _instance: wgpu::Instance,
    device: wgpu::Device,
    queue: wgpu::Queue,
    configuration: wgpu::SurfaceConfiguration,
    pipeline: wgpu::RenderPipeline,
    texture_layout: wgpu::BindGroupLayout,
    sampler: wgpu::Sampler,
    source_texture: Option<wgpu::Texture>,
    source_binding: Option<wgpu::BindGroup>,
    source_size: (u32, u32),
    vertices: wgpu::Buffer,
    surface_configured: bool,
}

impl WgpuPresenter {
    /// Attach wgpu to an SDL-created native window.
    pub(crate) fn new(window: &sdl2::video::Window) -> Result<Self, String> {
        let instance = wgpu::Instance::new(wgpu::InstanceDescriptor {
            backends: wgpu::Backends::PRIMARY,
            ..Default::default()
        });
        // SAFETY: `Host` stores this presenter before its SDL window, so the
        // surface is dropped first and the raw window/display handles remain
        // valid for the complete surface lifetime.
        let surface = unsafe {
            instance.create_surface_unsafe(
                wgpu::SurfaceTargetUnsafe::from_window(window)
                    .map_err(|error| error.to_string())?,
            )
        }
        .map_err(|error| error.to_string())?;
        let adapter = pollster::block_on(instance.request_adapter(&wgpu::RequestAdapterOptions {
            power_preference: wgpu::PowerPreference::HighPerformance,
            force_fallback_adapter: false,
            compatible_surface: Some(&surface),
        }))
        .ok_or_else(|| "wgpu could not find a graphics adapter for the SDL window".to_owned())?;
        let (device, queue) = pollster::block_on(adapter.request_device(
            &wgpu::DeviceDescriptor {
                label: Some("Quik Majik presentation device"),
                required_features: wgpu::Features::empty(),
                required_limits: wgpu::Limits::default(),
            },
            None,
        ))
        .map_err(|error| error.to_string())?;

        let capabilities = surface.get_capabilities(&adapter);
        let surface_format = capabilities
            .formats
            .iter()
            .copied()
            .find(wgpu::TextureFormat::is_srgb)
            .or_else(|| capabilities.formats.first().copied())
            .ok_or_else(|| "wgpu surface reported no supported texture format".to_owned())?;
        let present_mode = preferred_present_mode(&capabilities.present_modes)
            .ok_or_else(|| "wgpu surface reported no supported presentation mode".to_owned())?;
        let alpha_mode = capabilities
            .alpha_modes
            .first()
            .copied()
            .ok_or_else(|| "wgpu surface reported no supported alpha mode".to_owned())?;
        let (width, height) = window.drawable_size();
        let configuration = wgpu::SurfaceConfiguration {
            usage: wgpu::TextureUsages::RENDER_ATTACHMENT,
            format: surface_format,
            width: width.max(1),
            height: height.max(1),
            present_mode,
            alpha_mode,
            view_formats: Vec::new(),
            desired_maximum_frame_latency: 2,
        };
        if width != 0 && height != 0 {
            surface.configure(&device, &configuration);
        }

        let texture_layout = device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
            label: Some("Quik Majik framebuffer texture layout"),
            entries: &[
                wgpu::BindGroupLayoutEntry {
                    binding: 0,
                    visibility: wgpu::ShaderStages::FRAGMENT,
                    ty: wgpu::BindingType::Texture {
                        sample_type: wgpu::TextureSampleType::Float { filterable: true },
                        view_dimension: wgpu::TextureViewDimension::D2,
                        multisampled: false,
                    },
                    count: None,
                },
                wgpu::BindGroupLayoutEntry {
                    binding: 1,
                    visibility: wgpu::ShaderStages::FRAGMENT,
                    ty: wgpu::BindingType::Sampler(wgpu::SamplerBindingType::Filtering),
                    count: None,
                },
            ],
        });
        let sampler = device.create_sampler(&wgpu::SamplerDescriptor {
            label: Some("Quik Majik nearest-neighbour sampler"),
            address_mode_u: wgpu::AddressMode::ClampToEdge,
            address_mode_v: wgpu::AddressMode::ClampToEdge,
            address_mode_w: wgpu::AddressMode::ClampToEdge,
            mag_filter: wgpu::FilterMode::Nearest,
            min_filter: wgpu::FilterMode::Nearest,
            mipmap_filter: wgpu::FilterMode::Nearest,
            ..Default::default()
        });
        let shader = device.create_shader_module(wgpu::ShaderModuleDescriptor {
            label: Some("Quik Majik framebuffer compositor"),
            source: wgpu::ShaderSource::Wgsl(Cow::Borrowed(include_str!("frame.wgsl"))),
        });
        let pipeline_layout = device.create_pipeline_layout(&wgpu::PipelineLayoutDescriptor {
            label: Some("Quik Majik framebuffer pipeline layout"),
            bind_group_layouts: &[&texture_layout],
            push_constant_ranges: &[],
        });
        let pipeline = device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
            label: Some("Quik Majik framebuffer pipeline"),
            layout: Some(&pipeline_layout),
            vertex: wgpu::VertexState {
                module: &shader,
                entry_point: "vertex_main",
                buffers: &[wgpu::VertexBufferLayout {
                    array_stride: std::mem::size_of::<BlitVertex>() as wgpu::BufferAddress,
                    step_mode: wgpu::VertexStepMode::Vertex,
                    attributes: &[
                        wgpu::VertexAttribute {
                            format: wgpu::VertexFormat::Float32x2,
                            offset: 0,
                            shader_location: 0,
                        },
                        wgpu::VertexAttribute {
                            format: wgpu::VertexFormat::Float32x2,
                            offset: std::mem::size_of::<[f32; 2]>() as wgpu::BufferAddress,
                            shader_location: 1,
                        },
                    ],
                }],
                compilation_options: Default::default(),
            },
            fragment: Some(wgpu::FragmentState {
                module: &shader,
                entry_point: "fragment_main",
                targets: &[Some(wgpu::ColorTargetState {
                    format: surface_format,
                    blend: None,
                    write_mask: wgpu::ColorWrites::ALL,
                })],
                compilation_options: Default::default(),
            }),
            primitive: wgpu::PrimitiveState::default(),
            depth_stencil: None,
            multisample: wgpu::MultisampleState::default(),
            multiview: None,
        });
        let vertices = device.create_buffer_init(&wgpu::util::BufferInitDescriptor {
            label: Some("Quik Majik framebuffer blit vertices"),
            contents: &vec![
                0_u8;
                MAXIMUM_BLIT_COUNT
                    * VERTICES_PER_BLIT
                    * std::mem::size_of::<BlitVertex>()
            ],
            usage: wgpu::BufferUsages::VERTEX | wgpu::BufferUsages::COPY_DST,
        });

        Ok(Self {
            surface,
            _instance: instance,
            device,
            queue,
            configuration,
            pipeline,
            texture_layout,
            sampler,
            source_texture: None,
            source_binding: None,
            source_size: (0, 0),
            vertices,
            surface_configured: width != 0 && height != 0,
        })
    }

    fn resize_output(&mut self, width: u32, height: u32) {
        if width == 0 || height == 0 {
            return;
        }
        if self.surface_configured
            && self.configuration.width == width
            && self.configuration.height == height
        {
            return;
        }
        self.configuration.width = width;
        self.configuration.height = height;
        self.surface.configure(&self.device, &self.configuration);
        self.surface_configured = true;
    }

    fn prepare_source_texture(&mut self, width: u32, height: u32) {
        if self.source_size == (width, height) {
            return;
        }
        let texture = self.device.create_texture(&wgpu::TextureDescriptor {
            label: Some("Quik Majik RGBA framebuffer"),
            size: wgpu::Extent3d {
                width,
                height,
                depth_or_array_layers: 1,
            },
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format: wgpu::TextureFormat::Rgba8UnormSrgb,
            usage: wgpu::TextureUsages::COPY_DST | wgpu::TextureUsages::TEXTURE_BINDING,
            view_formats: &[],
        });
        let view = texture.create_view(&wgpu::TextureViewDescriptor::default());
        let binding = self.device.create_bind_group(&wgpu::BindGroupDescriptor {
            label: Some("Quik Majik RGBA framebuffer binding"),
            layout: &self.texture_layout,
            entries: &[
                wgpu::BindGroupEntry {
                    binding: 0,
                    resource: wgpu::BindingResource::TextureView(&view),
                },
                wgpu::BindGroupEntry {
                    binding: 1,
                    resource: wgpu::BindingResource::Sampler(&self.sampler),
                },
            ],
        });
        self.source_texture = Some(texture);
        self.source_binding = Some(binding);
        self.source_size = (width, height);
    }

    /// Upload and compose one completed framebuffer.
    pub(crate) fn present(
        &mut self,
        rgba: Option<&[u8]>,
        upload_region: Option<Rect>,
        source_size: (u32, u32),
        output_size: (u32, u32),
        blits: &[GpuBlit],
    ) -> Result<(), String> {
        let (source_width, source_height) = source_size;
        let (output_width, output_height) = output_size;
        if output_width == 0 || output_height == 0 {
            return Ok(());
        }
        if blits.len() > MAXIMUM_BLIT_COUNT {
            return Err(format!(
                "framebuffer compositor received {} blits, maximum is {MAXIMUM_BLIT_COUNT}",
                blits.len()
            ));
        }

        self.resize_output(output_width, output_height);
        if let Some(rgba) = rgba {
            let expected_length = source_width as usize * source_height as usize * 4;
            if rgba.len() != expected_length {
                return Err(format!(
                    "RGBA framebuffer has {} bytes, expected {expected_length}",
                    rgba.len()
                ));
            }
            let source_changed = self.source_size != source_size || self.source_texture.is_none();
            let upload_region =
                upload_region.unwrap_or_else(|| Rect::new(0, 0, source_width, source_height));
            if upload_region.x() < 0
                || upload_region.y() < 0
                || upload_region.right() > source_width as i32
                || upload_region.bottom() > source_height as i32
            {
                return Err(format!(
                    "GPU upload region {upload_region:?} exceeds {source_width}x{source_height}"
                ));
            }
            if source_changed
                && (upload_region.x() != 0
                    || upload_region.y() != 0
                    || upload_region.width() != source_width
                    || upload_region.height() != source_height)
            {
                return Err("a newly allocated GPU texture requires a complete upload".to_owned());
            }
            self.prepare_source_texture(source_width, source_height);
            let texture = self
                .source_texture
                .as_ref()
                .expect("source texture was prepared above");
            self.queue.write_texture(
                wgpu::ImageCopyTexture {
                    texture,
                    mip_level: 0,
                    origin: wgpu::Origin3d {
                        x: upload_region.x() as u32,
                        y: upload_region.y() as u32,
                        z: 0,
                    },
                    aspect: wgpu::TextureAspect::All,
                },
                rgba,
                wgpu::ImageDataLayout {
                    offset: (upload_region.y() as u64 * u64::from(source_width)
                        + upload_region.x() as u64)
                        * 4,
                    bytes_per_row: Some(source_width * 4),
                    rows_per_image: Some(source_height),
                },
                wgpu::Extent3d {
                    width: upload_region.width(),
                    height: upload_region.height(),
                    depth_or_array_layers: 1,
                },
            );
        } else if upload_region.is_some() {
            return Err("GPU upload region was provided without source pixels".to_owned());
        } else if self.source_size != source_size || self.source_texture.is_none() {
            return Err("camera refresh requested before its source frame was uploaded".to_owned());
        }

        let empty_vertex = BlitVertex {
            position: [0.0; 2],
            texture_coordinate: [0.0; 2],
        };
        let mut vertices = [empty_vertex; MAXIMUM_BLIT_COUNT * VERTICES_PER_BLIT];
        for (index, blit) in blits.iter().enumerate() {
            let start = index * VERTICES_PER_BLIT;
            vertices[start..start + VERTICES_PER_BLIT].copy_from_slice(&blit_vertices(
                *blit,
                source_size,
                output_size,
            ));
        }
        let vertices = &vertices[..blits.len() * VERTICES_PER_BLIT];
        self.queue
            .write_buffer(&self.vertices, 0, bytemuck::cast_slice(vertices));

        let frame = match self.surface.get_current_texture() {
            Ok(frame) => frame,
            Err(wgpu::SurfaceError::Lost | wgpu::SurfaceError::Outdated) => {
                self.surface.configure(&self.device, &self.configuration);
                self.surface_configured = true;
                self.surface
                    .get_current_texture()
                    .map_err(|error| error.to_string())?
            }
            Err(wgpu::SurfaceError::Timeout) => return Ok(()),
            Err(wgpu::SurfaceError::OutOfMemory) => {
                return Err("wgpu surface ran out of graphics memory".to_owned());
            }
        };
        let output = frame
            .texture
            .create_view(&wgpu::TextureViewDescriptor::default());
        let mut encoder = self
            .device
            .create_command_encoder(&wgpu::CommandEncoderDescriptor {
                label: Some("Quik Majik framebuffer command encoder"),
            });
        {
            let mut pass = encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
                label: Some("Quik Majik framebuffer render pass"),
                color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                    view: &output,
                    resolve_target: None,
                    ops: wgpu::Operations {
                        load: wgpu::LoadOp::Clear(wgpu::Color::BLACK),
                        store: wgpu::StoreOp::Store,
                    },
                })],
                depth_stencil_attachment: None,
                timestamp_writes: None,
                occlusion_query_set: None,
            });
            pass.set_pipeline(&self.pipeline);
            pass.set_bind_group(
                0,
                self.source_binding
                    .as_ref()
                    .expect("source binding was prepared above"),
                &[],
            );
            pass.set_vertex_buffer(0, self.vertices.slice(..));
            // Map, status, and message rectangles share one atomic pass. The
            // black clear remains visible everywhere those regions do not
            // cover, including areas exposed while zooming out.
            for blit_index in 0..blits.len() as u32 {
                let first_vertex = blit_index * VERTICES_PER_BLIT as u32;
                pass.draw(first_vertex..first_vertex + VERTICES_PER_BLIT as u32, 0..1);
            }
        }
        self.queue.submit([encoder.finish()]);
        frame.present();
        Ok(())
    }
}

fn blit_vertices(
    blit: GpuBlit,
    source_size: (u32, u32),
    output_size: (u32, u32),
) -> [BlitVertex; VERTICES_PER_BLIT] {
    let source_left = blit.source.x() as f32 / source_size.0 as f32;
    let source_top = blit.source.y() as f32 / source_size.1 as f32;
    let source_right = (blit.source.x() as f32 + blit.source.width() as f32) / source_size.0 as f32;
    let source_bottom =
        (blit.source.y() as f32 + blit.source.height() as f32) / source_size.1 as f32;
    let output_left = blit.destination.x() as f32;
    let output_top = blit.destination.y() as f32;
    let output_right = output_left + blit.destination.width() as f32;
    let output_bottom = output_top + blit.destination.height() as f32;
    let clip_left = output_left * 2.0 / output_size.0 as f32 - 1.0;
    let clip_right = output_right * 2.0 / output_size.0 as f32 - 1.0;
    let clip_top = 1.0 - output_top * 2.0 / output_size.1 as f32;
    let clip_bottom = 1.0 - output_bottom * 2.0 / output_size.1 as f32;
    let top_left = BlitVertex {
        position: [clip_left, clip_top],
        texture_coordinate: [source_left, source_top],
    };
    let top_right = BlitVertex {
        position: [clip_right, clip_top],
        texture_coordinate: [source_right, source_top],
    };
    let bottom_left = BlitVertex {
        position: [clip_left, clip_bottom],
        texture_coordinate: [source_left, source_bottom],
    };
    let bottom_right = BlitVertex {
        position: [clip_right, clip_bottom],
        texture_coordinate: [source_right, source_bottom],
    };
    [
        top_left,
        bottom_left,
        top_right,
        top_right,
        bottom_left,
        bottom_right,
    ]
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn blit_vertices_map_exact_source_and_output_edges() {
        let vertices = blit_vertices(
            GpuBlit {
                source: Rect::new(20, 10, 40, 20),
                destination: Rect::new(100, 50, 200, 100),
            },
            (80, 40),
            (400, 200),
        );
        assert_eq!(vertices[0].position, [-0.5, 0.5]);
        assert_eq!(vertices[0].texture_coordinate, [0.25, 0.25]);
        assert_eq!(vertices[5].position, [0.5, -0.5]);
        assert_eq!(vertices[5].texture_coordinate, [0.75, 0.75]);
    }

    #[test]
    fn mailbox_presentation_is_preferred_without_requiring_it() {
        assert_eq!(
            preferred_present_mode(&[wgpu::PresentMode::Fifo, wgpu::PresentMode::Mailbox]),
            Some(wgpu::PresentMode::Mailbox)
        );
        assert_eq!(
            preferred_present_mode(&[wgpu::PresentMode::Fifo]),
            Some(wgpu::PresentMode::Fifo)
        );
        assert_eq!(preferred_present_mode(&[]), None);
    }
}
