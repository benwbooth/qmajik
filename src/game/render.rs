//! On-the-fly EGA/CGA screen compositor.
//!
//! Assembles the game view — the terrain viewport plus object/creature sprites —
//! into an RGBA [`Framebuffer`] each frame, from the tiles decoded by
//! [`crate::original::packed`]. Nothing is pre-rendered to disk; a feature-gated
//! window (see `display.rs`) blits the framebuffer to screen. This mirrors the
//! audio side: synthesize/compose live rather than replay assets.
//!
//! The original renders 16×16-ish terrain tiles for a viewport window offset by
//! the scroll origin (`4057:0100/0102`), overlays object/creature PIC sprites
//! (boolean masks drawn in a colour), and surrounds it with a status panel. The
//! map-cell→tile mapping is passed in as a closure so this module stays pure
//! rendering, testable without the whole game state.

use crate::original::packed::{PictureMaskBitmap, TerrainTileBitmap};

/// EGA 16-colour palette (RGBA), matching `sheets.rs`.
pub const EGA_PALETTE: [[u8; 4]; 16] = [
    [0x00, 0x00, 0x00, 0xff],
    [0x00, 0x00, 0xaa, 0xff],
    [0x00, 0xaa, 0x00, 0xff],
    [0x00, 0xaa, 0xaa, 0xff],
    [0xaa, 0x00, 0x00, 0xff],
    [0xaa, 0x00, 0xaa, 0xff],
    [0xaa, 0x55, 0x00, 0xff],
    [0xaa, 0xaa, 0xaa, 0xff],
    [0x55, 0x55, 0x55, 0xff],
    [0x55, 0x55, 0xff, 0xff],
    [0x55, 0xff, 0x55, 0xff],
    [0x55, 0xff, 0xff, 0xff],
    [0xff, 0x55, 0x55, 0xff],
    [0xff, 0x55, 0xff, 0xff],
    [0xff, 0xff, 0x55, 0xff],
    [0xff, 0xff, 0xff, 0xff],
];

/// CGA palette 1 (high-intensity: black/cyan/magenta/white).
pub const CGA_COLOR_PALETTE: [[u8; 4]; 4] = [
    [0x00, 0x00, 0x00, 0xff],
    [0x55, 0xff, 0xff, 0xff],
    [0xff, 0x55, 0xff, 0xff],
    [0xff, 0xff, 0xff, 0xff],
];

/// Default colour the original draws PIC sprite masks in (bright white).
pub const DEFAULT_SPRITE_COLOR: [u8; 4] = [0xff, 0xff, 0xff, 0xff];

/// An RGBA framebuffer (`width * height * 4` bytes, row-major, top-left origin).
#[derive(Debug, Clone)]
pub struct Framebuffer {
    pub width: u32,
    pub height: u32,
    pub pixels: Vec<u8>,
}

impl Framebuffer {
    pub fn new(width: u32, height: u32) -> Self {
        Self {
            width,
            height,
            pixels: vec![0; width as usize * height as usize * 4],
        }
    }

    /// Encode the RGBA buffer as an uncompressed-zlib PNG — the port
    /// side of the whole-screen pixel oracle (task #7): dumped frames
    /// diff against `tools/vga_frame.py` captures via
    /// `tools/frame_diff.py`.
    pub fn to_png(&self) -> Vec<u8> {
        fn chunk(tag: &[u8; 4], body: &[u8]) -> Vec<u8> {
            let mut out = Vec::new();
            out.extend_from_slice(&(body.len() as u32).to_be_bytes());
            out.extend_from_slice(tag);
            out.extend_from_slice(body);
            let mut crc = 0xFFFF_FFFFu32;
            for &byte in tag.iter().chain(body) {
                crc ^= byte as u32;
                for _ in 0..8 {
                    crc = if crc & 1 != 0 {
                        (crc >> 1) ^ 0xEDB8_8320
                    } else {
                        crc >> 1
                    };
                }
            }
            out.extend_from_slice(&(!crc).to_be_bytes());
            out
        }
        let mut raw = Vec::new();
        for y in 0..self.height as usize {
            raw.push(0u8); // filter none
            let row = &self.pixels[y * self.width as usize * 4..][..self.width as usize * 4];
            raw.extend_from_slice(row);
        }
        // stored-deflate zlib stream
        let mut z = vec![0x78, 0x01];
        let mut adler = (1u32, 0u32);
        for chunk_bytes in raw.chunks(0xFFFF) {
            let last = chunk_bytes.as_ptr() as usize + chunk_bytes.len()
                == raw.as_ptr() as usize + raw.len();
            z.push(if last { 1 } else { 0 });
            z.extend_from_slice(&(chunk_bytes.len() as u16).to_le_bytes());
            z.extend_from_slice(&(!(chunk_bytes.len() as u16)).to_le_bytes());
            z.extend_from_slice(chunk_bytes);
        }
        for &byte in &raw {
            adler.0 = (adler.0 + byte as u32) % 65521;
            adler.1 = (adler.1 + adler.0) % 65521;
        }
        z.extend_from_slice(&((adler.1 << 16) | adler.0).to_be_bytes());
        let mut ihdr = Vec::new();
        ihdr.extend_from_slice(&self.width.to_be_bytes());
        ihdr.extend_from_slice(&self.height.to_be_bytes());
        ihdr.extend_from_slice(&[8, 6, 0, 0, 0]); // 8-bit RGBA
        let mut png = b"\x89PNG\r\n\x1a\n".to_vec();
        png.extend(chunk(b"IHDR", &ihdr));
        png.extend(chunk(b"IDAT", &z));
        png.extend(chunk(b"IEND", &[]));
        png
    }

    /// Wrap an existing RGBA buffer (e.g. a decoded `.EGA` image) as a
    /// framebuffer. Panics if `pixels.len() != width * height * 4`.
    pub fn from_rgba(width: u32, height: u32, pixels: Vec<u8>) -> Self {
        assert_eq!(pixels.len(), width as usize * height as usize * 4);
        Self {
            width,
            height,
            pixels,
        }
    }

    /// Copy another framebuffer onto this one at `(dx, dy)` (opaque). Off-screen
    /// pixels are clipped.
    pub fn blit(&mut self, dx: i32, dy: i32, src: &Framebuffer) {
        for y in 0..src.height {
            for x in 0..src.width {
                let i = ((y * src.width + x) * 4) as usize;
                let color = [
                    src.pixels[i],
                    src.pixels[i + 1],
                    src.pixels[i + 2],
                    src.pixels[i + 3],
                ];
                self.set_pixel(dx + x as i32, dy + y as i32, color);
            }
        }
    }

    /// Blit another framebuffer treating pure black as transparent — for overlaying
    /// EGA art (logo/dragon, black background) onto a non-black surface.
    pub fn blit_transparent_black(&mut self, dx: i32, dy: i32, src: &Framebuffer) {
        for y in 0..src.height {
            for x in 0..src.width {
                let i = ((y * src.width + x) * 4) as usize;
                let (r, g, b) = (src.pixels[i], src.pixels[i + 1], src.pixels[i + 2]);
                if r == 0 && g == 0 && b == 0 {
                    continue;
                }
                self.set_pixel(dx + x as i32, dy + y as i32, [r, g, b, 0xff]);
            }
        }
    }

    /// Fill the whole framebuffer with one colour.
    pub fn clear(&mut self, color: [u8; 4]) {
        for chunk in self.pixels.chunks_exact_mut(4) {
            chunk.copy_from_slice(&color);
        }
    }

    /// Write one pixel, ignoring out-of-bounds coordinates (so tiles can straddle
    /// the viewport edge without panicking).
    #[inline]
    pub fn set_pixel(&mut self, x: i32, y: i32, color: [u8; 4]) {
        if x < 0 || y < 0 || x as u32 >= self.width || y as u32 >= self.height {
            return;
        }
        let index = ((y as u32 * self.width + x as u32) * 4) as usize;
        self.pixels[index..index + 4].copy_from_slice(&color);
    }

    /// Draw a palette-indexed terrain tile with its top-left at `(dx, dy)`.
    pub fn blit_terrain(
        &mut self,
        dx: i32,
        dy: i32,
        tile: &TerrainTileBitmap,
        palette: &[[u8; 4]],
    ) {
        for y in 0..tile.height {
            for x in 0..tile.width {
                let index = tile.pixel(x, y).unwrap_or(0) as usize;
                let color = palette.get(index).copied().unwrap_or(EGA_PALETTE[0]);
                self.set_pixel(dx + x as i32, dy + y as i32, color);
            }
        }
    }

    /// Draw a PIC sprite mask at `(dx, dy)` in `color`, only where the mask is
    /// set (the cleared pixels are transparent, so terrain shows through).
    pub fn blit_sprite(&mut self, dx: i32, dy: i32, sprite: &PictureMaskBitmap, color: [u8; 4]) {
        for y in 0..sprite.height {
            for x in 0..sprite.width {
                if sprite.pixel(x, y).unwrap_or(false) {
                    self.set_pixel(dx + x as i32, dy + y as i32, color);
                }
            }
        }
    }

    /// Draw `text` at `(x, y)` in `color` using the recovered 8×8 game font
    /// ([`crate::original::bgi_font`]); fixed-width, 8 px per character.
    pub fn draw_text(&mut self, x: i32, y: i32, text: &str, color: [u8; 4]) {
        for (i, ch) in text.bytes().enumerate() {
            let glyph = crate::original::bgi_font::glyph(ch);
            let gx = x + i as i32 * 8;
            for (row, bits) in glyph.iter().enumerate() {
                for bit in 0..8 {
                    if (bits >> (7 - bit)) & 1 != 0 {
                        self.set_pixel(gx + bit, y + row as i32, color);
                    }
                }
            }
        }
    }

    /// Width in pixels a `draw_text` string will occupy (8 px per char).
    pub fn text_width(text: &str) -> u32 {
        text.len() as u32 * 8
    }

    /// Pack to `0x00RRGGBB` per pixel — the format windowing crates like minifb
    /// expect.
    pub fn to_argb_u32(&self) -> Vec<u32> {
        self.pixels
            .chunks_exact(4)
            .map(|p| (p[0] as u32) << 16 | (p[1] as u32) << 8 | p[2] as u32)
            .collect()
    }
}

/// Geometry of the terrain viewport within the screen.
#[derive(Debug, Clone, Copy)]
pub struct ViewportLayout {
    /// Pixel offset of the viewport's top-left within the framebuffer.
    pub origin_x: i32,
    pub origin_y: i32,
    /// Visible tile columns/rows.
    pub cols: u32,
    pub rows: u32,
    /// Tile pixel size.
    pub tile_width: u32,
    pub tile_height: u32,
}

impl ViewportLayout {
    /// Framebuffer pixel of a viewport cell's top-left.
    pub fn cell_pixel(&self, col: u32, row: u32) -> (i32, i32) {
        (
            self.origin_x + (col * self.tile_width) as i32,
            self.origin_y + (row * self.tile_height) as i32,
        )
    }
}

/// Composite a viewport of terrain onto `fb`. `terrain_index_at(col, row)` maps a
/// visible cell to an index into `tiles` (or `None` to leave it as-is — e.g. the
/// unexplored void). Pure rendering: the caller supplies the map→tile mapping.
pub fn render_terrain_viewport(
    fb: &mut Framebuffer,
    layout: &ViewportLayout,
    tiles: &[TerrainTileBitmap],
    palette: &[[u8; 4]],
    terrain_index_at: impl Fn(u32, u32) -> Option<usize>,
) {
    for row in 0..layout.rows {
        for col in 0..layout.cols {
            if let Some(index) = terrain_index_at(col, row) {
                if let Some(tile) = tiles.get(index) {
                    let (px, py) = layout.cell_pixel(col, row);
                    fb.blit_terrain(px, py, tile, palette);
                }
            }
        }
    }
}

/// A sprite to overlay at a viewport cell (object/creature), with its colour.
#[derive(Debug, Clone, Copy)]
pub struct SpritePlacement {
    pub col: u32,
    pub row: u32,
    pub sprite_index: usize,
    pub color: [u8; 4],
}

/// Overlay object/creature sprites onto `fb` after the terrain pass.
pub fn render_sprite_overlay(
    fb: &mut Framebuffer,
    layout: &ViewportLayout,
    sprites: &[PictureMaskBitmap],
    placements: &[SpritePlacement],
) {
    for placement in placements {
        if let Some(sprite) = sprites.get(placement.sprite_index) {
            let (px, py) = layout.cell_pixel(placement.col, placement.row);
            fb.blit_sprite(px, py, sprite, placement.color);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn solid_terrain(width: u16, height: u16, color_index: u8) -> TerrainTileBitmap {
        let bytes = vec![color_index; width as usize * height as usize];
        TerrainTileBitmap::from_indices(width, height, bytes)
    }

    #[test]
    fn framebuffer_clear_and_set_pixel() {
        let mut fb = Framebuffer::new(4, 4);
        fb.clear([10, 20, 30, 255]);
        assert_eq!(&fb.pixels[0..4], &[10, 20, 30, 255]);
        fb.set_pixel(1, 1, [1, 2, 3, 255]);
        let idx = ((1 * 4 + 1) * 4) as usize;
        assert_eq!(&fb.pixels[idx..idx + 4], &[1, 2, 3, 255]);
        // Out-of-bounds is a no-op, not a panic.
        fb.set_pixel(-1, 0, [9, 9, 9, 9]);
        fb.set_pixel(4, 4, [9, 9, 9, 9]);
    }

    #[test]
    fn terrain_viewport_places_tiles_by_index() {
        let tiles = [solid_terrain(2, 2, 4), solid_terrain(2, 2, 10)];
        let layout = ViewportLayout {
            origin_x: 0,
            origin_y: 0,
            cols: 2,
            rows: 1,
            tile_width: 2,
            tile_height: 2,
        };
        let mut fb = Framebuffer::new(4, 2);
        // col 0 -> tile 0 (red index 4), col 1 -> tile 1 (green index 10).
        render_terrain_viewport(&mut fb, &layout, &tiles, &EGA_PALETTE, |col, _| {
            Some(col as usize)
        });
        assert_eq!(&fb.pixels[0..4], &EGA_PALETTE[4]); // top-left is red
        let col1 = ((0 * 4 + 2) * 4) as usize;
        assert_eq!(&fb.pixels[col1..col1 + 4], &EGA_PALETTE[10]); // green
    }

    #[test]
    fn sprite_overlay_is_transparent_where_mask_clear() {
        let tiles = [solid_terrain(2, 2, 4)];
        let layout = ViewportLayout {
            origin_x: 0,
            origin_y: 0,
            cols: 1,
            rows: 1,
            tile_width: 2,
            tile_height: 2,
        };
        let mut fb = Framebuffer::new(2, 2);
        render_terrain_viewport(&mut fb, &layout, &tiles, &EGA_PALETTE, |_, _| Some(0));
        // Sprite mask: only top-left pixel set.
        let sprite = PictureMaskBitmap::from_mask(2, 2, vec![true, false, false, false]);
        render_sprite_overlay(
            &mut fb,
            &layout,
            std::slice::from_ref(&sprite),
            &[SpritePlacement {
                col: 0,
                row: 0,
                sprite_index: 0,
                color: DEFAULT_SPRITE_COLOR,
            }],
        );
        assert_eq!(&fb.pixels[0..4], &DEFAULT_SPRITE_COLOR); // masked pixel drawn
        assert_eq!(&fb.pixels[4..8], &EGA_PALETTE[4]); // unmasked -> terrain shows
    }
}

#[cfg(test)]
mod png_tests {
    use super::*;

    #[test]
    fn to_png_roundtrips_header_and_size() {
        let mut fb = Framebuffer::new(8, 4);
        fb.clear([1, 2, 3, 255]);
        let png = fb.to_png();
        assert_eq!(&png[..8], b"\x89PNG\r\n\x1a\n");
        // IHDR width/height at fixed offsets 16/20
        assert_eq!(u32::from_be_bytes(png[16..20].try_into().unwrap()), 8);
        assert_eq!(u32::from_be_bytes(png[20..24].try_into().unwrap()), 4);
        assert_eq!(&png[png.len() - 8..png.len() - 4], b"IEND");
    }
}
