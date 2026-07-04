pub const ORIGINAL_SELECTION_MENU_SHORTCUTS: [char; ORIGINAL_SELECTION_MENU_OPTION_CAPACITY] = [
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's',
    't', 'u', 'v', 'w', 'x', 'y', 'z', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L',
    'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
];
pub const ORIGINAL_SELECTION_MENU_OPTION_CAPACITY: usize = 0x34;
pub const ORIGINAL_SELECTION_MENU_BLANK_LINE: &str = " ";
pub const ORIGINAL_SELECTION_MENU_DELIMITER: char = ':';
pub const ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD: u16 = 2;
pub const ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS: usize = 0x18;
pub const ORIGINAL_SELECTION_MENU_CAPTURED_DISPLAY_ATTRIBUTE: u8 = 0;
pub const ORIGINAL_SELECTION_MENU_TEXT_CLEAR_FIRST_ROW: usize = 1;
pub const ORIGINAL_SELECTION_MENU_MAP_X_MAX: i16 = 0x63;
pub const ORIGINAL_SELECTION_MENU_MAP_Y_MAX: i16 = 0x31;
pub const ORIGINAL_SELECTION_MENU_PAGE_STEP: usize = 0x0e;
pub const ORIGINAL_SELECTION_MENU_LAST_VISIBLE_INDEX_SPAN: usize = 0x0e;
pub const ORIGINAL_SELECTION_MENU_PAGING_OPTION_THRESHOLD: usize = 0x0f;
pub const ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS: usize = 0x10;
pub const ORIGINAL_SELECTION_MENU_ESCAPE_KEY: char = '\x1b';
pub const ORIGINAL_SELECTION_MENU_HELP_KEY: char = '?';
pub const ORIGINAL_SELECTION_MENU_NEXT_PAGE_KEY: char = ' ';
pub const ORIGINAL_SELECTION_MENU_PREVIOUS_PAGE_KEY: char = '-';
pub const ORIGINAL_SELECTION_MENU_PROMPT_RANGE_PREFIX: &str = " [";
pub const ORIGINAL_SELECTION_MENU_PROMPT_RANGE_SEPARATOR: &str = " - ";
pub const ORIGINAL_SELECTION_MENU_PROMPT_INLINE_SUFFIX: &str = " ? esc] ";
pub const ORIGINAL_SELECTION_MENU_PROMPT_HELP_SUFFIX: &str = " ? esc]";
pub const ORIGINAL_SELECTION_MENU_PROMPT_PAGING_SUFFIX: &str = ", <SPACE> next pg, - prev pg,";
pub const ORIGINAL_SELECTION_MENU_PROMPT_ESCAPE_SUFFIX: &str = " <ESC>]";
pub const ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH: usize = 0x38;

#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct SelectionMenu<T> {
    pub next_shortcut_index: usize,
    pub options: Vec<SelectionMenuOption<T>>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuOption<T> {
    pub shortcut: char,
    pub payload: T,
    pub detail_text: Option<String>,
    pub display_line: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SelectionMenuClearOutcome {
    pub cleared_options: usize,
    pub dos_return: u16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum SelectionMenuAppendEffect {
    Added { option_index: usize, shortcut: char },
    IgnoredFull,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuAppendOutcome {
    pub effect: SelectionMenuAppendEffect,
    pub display_line: Option<String>,
    pub dos_return: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SelectionMenuPage {
    pub first_option_index: usize,
    pub last_option_index: usize,
    pub backdrop_rows: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SelectionMenuKeyAction {
    NoOptions,
    Cancel,
    ShowMenu,
    PageChanged(SelectionMenuPage),
    SelectOption { option_index: usize },
    NoMatch,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuOptionRow {
    pub option_index: usize,
    pub visible_row: usize,
    pub display_line: String,
    pub payload_label: String,
}

impl SelectionMenuOptionRow {
    pub fn combined_text(&self) -> String {
        let mut text = self.display_line.clone();
        text.push_str(&self.payload_label);
        text
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuPayloadDescriptor {
    pub name: String,
    pub numeric_suffix: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SelectionMenuViewportOrigin {
    pub x: i16,
    pub y: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuTextBackdrop {
    pub rows: usize,
    pub glyphs: Vec<char>,
}

impl SelectionMenuTextBackdrop {
    pub fn glyph_at(&self, row: usize, column: usize) -> Option<char> {
        if row >= self.rows || column >= ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS {
            return None;
        }

        self.glyphs
            .get(row * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS + column)
            .copied()
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuBackdropCaptureOutcome {
    pub text_backdrop: Option<SelectionMenuTextBackdrop>,
    pub dos_return: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SelectionMenuTextClearCell {
    pub row: usize,
    pub column: usize,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum SelectionMenuDisplayClearPlan {
    GraphicsDriverRefresh,
    TextGridCells(Vec<SelectionMenuTextClearCell>),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuDisplayClearOutcome {
    pub plan: SelectionMenuDisplayClearPlan,
    pub dos_return: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SelectionMenuTextRedrawGlyph {
    pub cell: SelectionMenuTextClearCell,
    pub glyph: char,
    pub display_attribute: u8,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuTextBackdropRestore {
    pub clear_cells: Vec<SelectionMenuTextClearCell>,
    pub redraw_glyphs: Vec<SelectionMenuTextRedrawGlyph>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum SelectionMenuBackdropRestorePlan {
    GraphicsDriverRefresh,
    TextGrid(SelectionMenuTextBackdropRestore),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectionMenuBackdropRestoreOutcome {
    pub plan: SelectionMenuBackdropRestorePlan,
    pub dos_return: u16,
}

pub fn clear_selection_menu<T>(menu: &mut SelectionMenu<T>) -> SelectionMenuClearOutcome {
    let cleared_options = menu.options.len();
    menu.options.clear();
    menu.next_shortcut_index = 0;

    SelectionMenuClearOutcome {
        cleared_options,
        dos_return: 0,
    }
}

pub fn append_selection_menu_option<T>(
    menu: &mut SelectionMenu<T>,
    payload: T,
    detail_text: Option<&str>,
) -> SelectionMenuAppendOutcome {
    if menu.options.len() >= ORIGINAL_SELECTION_MENU_OPTION_CAPACITY
        || menu.next_shortcut_index >= ORIGINAL_SELECTION_MENU_SHORTCUTS.len()
    {
        return SelectionMenuAppendOutcome {
            effect: SelectionMenuAppendEffect::IgnoredFull,
            display_line: None,
            dos_return: 0,
        };
    }

    let shortcut = ORIGINAL_SELECTION_MENU_SHORTCUTS[menu.next_shortcut_index];
    let display_line = selection_menu_display_line(shortcut, detail_text);
    let option_index = menu.options.len();
    menu.options.push(SelectionMenuOption {
        shortcut,
        payload,
        detail_text: detail_text.map(str::to_owned),
        display_line: display_line.clone(),
    });
    menu.next_shortcut_index += 1;

    SelectionMenuAppendOutcome {
        effect: SelectionMenuAppendEffect::Added {
            option_index,
            shortcut,
        },
        display_line: Some(display_line),
        dos_return: 0,
    }
}

pub fn selection_menu_display_line(shortcut: char, detail_text: Option<&str>) -> String {
    let mut line = String::new();
    line.push(shortcut);
    line.push(ORIGINAL_SELECTION_MENU_DELIMITER);

    if let Some(detail_text) = detail_text {
        line.push_str(detail_text);
        line.push(ORIGINAL_SELECTION_MENU_DELIMITER);
    }

    line
}

/// Recovered from the page setup in `0f48:3783`.
pub fn initial_selection_menu_page(option_count: usize) -> Option<SelectionMenuPage> {
    if option_count == 0 {
        return None;
    }

    let last_option_index = (option_count - 1).min(ORIGINAL_SELECTION_MENU_LAST_VISIBLE_INDEX_SPAN);
    Some(SelectionMenuPage {
        first_option_index: 0,
        last_option_index,
        backdrop_rows: selection_menu_backdrop_rows_for_options(option_count),
    })
}

pub fn selection_menu_backdrop_rows_for_options(option_count: usize) -> usize {
    if option_count > ORIGINAL_SELECTION_MENU_PAGING_OPTION_THRESHOLD {
        ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS
    } else {
        option_count.saturating_add(1)
    }
}

pub fn selection_menu_has_paging(option_count: usize) -> bool {
    option_count > ORIGINAL_SELECTION_MENU_PAGING_OPTION_THRESHOLD
}

pub fn next_selection_menu_page(
    option_count: usize,
    current_page: SelectionMenuPage,
) -> Option<SelectionMenuPage> {
    if option_count == 0 {
        return None;
    }

    let last_available_index = option_count - 1;
    let (first_option_index, last_option_index) = if current_page
        .last_option_index
        .saturating_add(ORIGINAL_SELECTION_MENU_PAGE_STEP)
        <= last_available_index
    {
        (
            current_page
                .first_option_index
                .saturating_add(ORIGINAL_SELECTION_MENU_PAGE_STEP),
            current_page
                .last_option_index
                .saturating_add(ORIGINAL_SELECTION_MENU_PAGE_STEP),
        )
    } else {
        (
            last_available_index.saturating_sub(ORIGINAL_SELECTION_MENU_PAGE_STEP),
            last_available_index,
        )
    };

    Some(SelectionMenuPage {
        first_option_index,
        last_option_index,
        backdrop_rows: selection_menu_backdrop_rows_for_options(option_count),
    })
}

pub fn previous_selection_menu_page(
    option_count: usize,
    current_page: SelectionMenuPage,
) -> Option<SelectionMenuPage> {
    if option_count == 0 {
        return None;
    }

    let (first_option_index, last_option_index) =
        if current_page.first_option_index >= ORIGINAL_SELECTION_MENU_PAGE_STEP {
            (
                current_page.first_option_index - ORIGINAL_SELECTION_MENU_PAGE_STEP,
                current_page
                    .last_option_index
                    .saturating_sub(ORIGINAL_SELECTION_MENU_PAGE_STEP),
            )
        } else {
            (
                0,
                (option_count - 1).min(ORIGINAL_SELECTION_MENU_LAST_VISIBLE_INDEX_SPAN),
            )
        };

    Some(SelectionMenuPage {
        first_option_index,
        last_option_index,
        backdrop_rows: selection_menu_backdrop_rows_for_options(option_count),
    })
}

pub fn selection_menu_initial_prompt_line<T>(
    prompt: &str,
    menu: &SelectionMenu<T>,
) -> Option<String> {
    let first_shortcut = menu.options.first()?.shortcut;
    let last_shortcut = menu.options.last()?.shortcut;

    Some(format!(
        "{prompt}{ORIGINAL_SELECTION_MENU_PROMPT_RANGE_PREFIX}{first_shortcut}{ORIGINAL_SELECTION_MENU_PROMPT_RANGE_SEPARATOR}{last_shortcut}{ORIGINAL_SELECTION_MENU_PROMPT_INLINE_SUFFIX}"
    ))
}

/// Recovered from the compact prompt in `0f48:3b9f`.
pub fn selection_menu_help_prompt_line<T>(prompt: &str, menu: &SelectionMenu<T>) -> Option<String> {
    let first_shortcut = menu.options.first()?.shortcut;
    let last_shortcut = menu.options.last()?.shortcut;

    Some(format!(
        "{prompt}{ORIGINAL_SELECTION_MENU_PROMPT_RANGE_PREFIX}{first_shortcut}{ORIGINAL_SELECTION_MENU_PROMPT_RANGE_SEPARATOR}{last_shortcut}{ORIGINAL_SELECTION_MENU_PROMPT_HELP_SUFFIX}"
    ))
}

pub fn selection_menu_paged_prompt_line<T>(
    prompt: &str,
    menu: &SelectionMenu<T>,
    page: SelectionMenuPage,
) -> Option<String> {
    let first_shortcut = menu.options.get(page.first_option_index)?.shortcut;
    let last_shortcut = menu.options.get(page.last_option_index)?.shortcut;
    let mut line = format!(
        "{prompt}{ORIGINAL_SELECTION_MENU_PROMPT_RANGE_PREFIX}{first_shortcut}{ORIGINAL_SELECTION_MENU_PROMPT_RANGE_SEPARATOR}{last_shortcut}"
    );

    if selection_menu_has_paging(menu.options.len()) {
        line.push_str(ORIGINAL_SELECTION_MENU_PROMPT_PAGING_SUFFIX);
    }

    line.push_str(ORIGINAL_SELECTION_MENU_PROMPT_ESCAPE_SUFFIX);
    Some(line)
}

pub fn resolve_selection_menu_key<T>(
    menu: &SelectionMenu<T>,
    current_page: SelectionMenuPage,
    key: char,
) -> SelectionMenuKeyAction {
    if menu.options.is_empty() {
        return SelectionMenuKeyAction::NoOptions;
    }

    match key {
        ORIGINAL_SELECTION_MENU_ESCAPE_KEY => SelectionMenuKeyAction::Cancel,
        ORIGINAL_SELECTION_MENU_HELP_KEY => SelectionMenuKeyAction::ShowMenu,
        ORIGINAL_SELECTION_MENU_NEXT_PAGE_KEY if selection_menu_has_paging(menu.options.len()) => {
            next_selection_menu_page(menu.options.len(), current_page)
                .map(SelectionMenuKeyAction::PageChanged)
                .unwrap_or(SelectionMenuKeyAction::NoOptions)
        }
        ORIGINAL_SELECTION_MENU_PREVIOUS_PAGE_KEY
            if selection_menu_has_paging(menu.options.len()) =>
        {
            previous_selection_menu_page(menu.options.len(), current_page)
                .map(SelectionMenuKeyAction::PageChanged)
                .unwrap_or(SelectionMenuKeyAction::NoOptions)
        }
        _ => menu
            .options
            .iter()
            .position(|option| option.shortcut == key)
            .map(|option_index| SelectionMenuKeyAction::SelectOption { option_index })
            .unwrap_or(SelectionMenuKeyAction::NoMatch),
    }
}

/// Recovered from the descriptor-labeled option rows in `0f48:3b9f`.
pub fn plan_selection_menu_descriptor_option_rows<T, F>(
    menu: &SelectionMenu<T>,
    include_numeric_suffix: bool,
    mut descriptor_for: F,
) -> Vec<SelectionMenuOptionRow>
where
    F: FnMut(&T) -> Option<SelectionMenuPayloadDescriptor>,
{
    menu.options
        .iter()
        .enumerate()
        .map(|(option_index, option)| {
            let payload_label = descriptor_for(&option.payload)
                .map(|descriptor| {
                    if include_numeric_suffix {
                        format!("{} ({})", descriptor.name, descriptor.numeric_suffix)
                    } else {
                        descriptor.name
                    }
                })
                .unwrap_or_default();

            SelectionMenuOptionRow {
                option_index,
                visible_row: option_index + 1,
                display_line: option.display_line.clone(),
                payload_label,
            }
        })
        .collect()
}

/// Recovered from the option-row display loop in `0f48:3783`.
pub fn plan_selection_menu_option_rows<T, F>(
    menu: &SelectionMenu<T>,
    page: SelectionMenuPage,
    mut payload_label_for: F,
) -> Vec<SelectionMenuOptionRow>
where
    F: FnMut(&T) -> String,
{
    if menu.options.is_empty() || page.first_option_index >= menu.options.len() {
        return Vec::new();
    }

    let last_option_index = page.last_option_index.min(menu.options.len() - 1);
    (page.first_option_index..=last_option_index)
        .enumerate()
        .map(|(visible_row_index, option_index)| {
            let option = &menu.options[option_index];
            let payload_label = truncate_selection_menu_payload_label(
                &option.display_line,
                &payload_label_for(&option.payload),
            );

            SelectionMenuOptionRow {
                option_index,
                visible_row: visible_row_index + 1,
                display_line: option.display_line.clone(),
                payload_label,
            }
        })
        .collect()
}

pub fn truncate_selection_menu_payload_label(display_line: &str, payload_label: &str) -> String {
    let available_payload_columns =
        ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH.saturating_sub(display_line.chars().count());

    payload_label
        .chars()
        .take(available_payload_columns)
        .collect()
}

pub fn plan_selection_menu_display_clear(
    original_display_mode_word: u16,
    rows: usize,
) -> SelectionMenuDisplayClearOutcome {
    if original_display_mode_word == ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD {
        return SelectionMenuDisplayClearOutcome {
            plan: SelectionMenuDisplayClearPlan::GraphicsDriverRefresh,
            dos_return: 0,
        };
    }

    let mut cells = Vec::with_capacity(rows * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS);
    for row in ORIGINAL_SELECTION_MENU_TEXT_CLEAR_FIRST_ROW..rows.saturating_add(1) {
        for column in 0..ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS {
            cells.push(SelectionMenuTextClearCell { row, column });
        }
    }

    SelectionMenuDisplayClearOutcome {
        plan: SelectionMenuDisplayClearPlan::TextGridCells(cells),
        dos_return: 0,
    }
}

pub fn capture_selection_menu_text_backdrop<F>(
    original_display_mode_word: u16,
    origin: SelectionMenuViewportOrigin,
    rows: usize,
    mut map_glyph_at: F,
) -> SelectionMenuBackdropCaptureOutcome
where
    F: FnMut(i16, i16) -> Option<char>,
{
    if original_display_mode_word == ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD {
        return SelectionMenuBackdropCaptureOutcome {
            text_backdrop: None,
            dos_return: 0,
        };
    }

    let mut glyphs = Vec::with_capacity(rows * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS);
    for row in 0..rows {
        let map_y = origin.y.wrapping_add(row as i16);
        for column in 0..ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS {
            let map_x = origin.x.wrapping_add(column as i16);
            let glyph = if map_x > ORIGINAL_SELECTION_MENU_MAP_X_MAX
                || map_y > ORIGINAL_SELECTION_MENU_MAP_Y_MAX
            {
                ' '
            } else {
                map_glyph_at(map_x, map_y).unwrap_or(' ')
            };
            glyphs.push(glyph);
        }
    }

    SelectionMenuBackdropCaptureOutcome {
        text_backdrop: Some(SelectionMenuTextBackdrop { rows, glyphs }),
        dos_return: 0,
    }
}

/// Recovered from `0f48:35f4`.
pub fn plan_selection_menu_backdrop_restore(
    original_display_mode_word: u16,
    backdrop: &SelectionMenuTextBackdrop,
) -> SelectionMenuBackdropRestoreOutcome {
    if original_display_mode_word == ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD {
        return SelectionMenuBackdropRestoreOutcome {
            plan: SelectionMenuBackdropRestorePlan::GraphicsDriverRefresh,
            dos_return: 0,
        };
    }

    let mut clear_cells =
        Vec::with_capacity(backdrop.rows * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS);
    let mut redraw_glyphs = Vec::new();

    for backdrop_row in 0..backdrop.rows {
        let screen_row = backdrop_row + ORIGINAL_SELECTION_MENU_TEXT_CLEAR_FIRST_ROW;
        for column in 0..ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS {
            let cell = SelectionMenuTextClearCell {
                row: screen_row,
                column,
            };
            clear_cells.push(cell);

            let glyph = backdrop.glyph_at(backdrop_row, column).unwrap_or(' ');
            if glyph != ' ' {
                redraw_glyphs.push(SelectionMenuTextRedrawGlyph {
                    cell,
                    glyph,
                    display_attribute: ORIGINAL_SELECTION_MENU_CAPTURED_DISPLAY_ATTRIBUTE,
                });
            }
        }
    }

    SelectionMenuBackdropRestoreOutcome {
        plan: SelectionMenuBackdropRestorePlan::TextGrid(SelectionMenuTextBackdropRestore {
            clear_cells,
            redraw_glyphs,
        }),
        dos_return: 0,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn menu_with_options(count: usize) -> SelectionMenu<usize> {
        let mut menu = SelectionMenu::default();
        for index in 0..count {
            append_selection_menu_option(&mut menu, index, None);
        }
        menu
    }

    #[test]
    fn clear_selection_menu_matches_original_counter_reset() {
        let mut menu = SelectionMenu {
            next_shortcut_index: 2,
            options: vec![
                SelectionMenuOption {
                    shortcut: 'a',
                    payload: 10,
                    detail_text: Some("dagger".to_owned()),
                    display_line: "a:dagger:".to_owned(),
                },
                SelectionMenuOption {
                    shortcut: 'b',
                    payload: 11,
                    detail_text: None,
                    display_line: "b:".to_owned(),
                },
            ],
        };

        assert_eq!(
            clear_selection_menu(&mut menu),
            SelectionMenuClearOutcome {
                cleared_options: 2,
                dos_return: 0,
            }
        );
        assert_eq!(menu.next_shortcut_index, 0);
        assert!(menu.options.is_empty());
    }

    #[test]
    fn append_selection_menu_option_uses_original_shortcut_sequence() {
        let mut menu = SelectionMenu::default();

        assert_eq!(
            append_selection_menu_option(&mut menu, 42, Some("iron ration")),
            SelectionMenuAppendOutcome {
                effect: SelectionMenuAppendEffect::Added {
                    option_index: 0,
                    shortcut: 'a',
                },
                display_line: Some("a:iron ration:".to_owned()),
                dos_return: 0,
            }
        );
        assert_eq!(
            append_selection_menu_option(&mut menu, 43, None),
            SelectionMenuAppendOutcome {
                effect: SelectionMenuAppendEffect::Added {
                    option_index: 1,
                    shortcut: 'b',
                },
                display_line: Some("b:".to_owned()),
                dos_return: 0,
            }
        );

        assert_eq!(
            menu.options,
            vec![
                SelectionMenuOption {
                    shortcut: 'a',
                    payload: 42,
                    detail_text: Some("iron ration".to_owned()),
                    display_line: "a:iron ration:".to_owned(),
                },
                SelectionMenuOption {
                    shortcut: 'b',
                    payload: 43,
                    detail_text: None,
                    display_line: "b:".to_owned(),
                },
            ]
        );
    }

    #[test]
    fn append_selection_menu_option_preserves_non_null_empty_detail() {
        let mut menu = SelectionMenu::default();

        append_selection_menu_option(&mut menu, 1, Some(""));

        assert_eq!(menu.options[0].display_line, "a::");
        assert_eq!(menu.options[0].detail_text, Some(String::new()));
    }

    #[test]
    fn append_selection_menu_option_matches_original_capacity_gate() {
        let mut menu = SelectionMenu::default();

        for index in 0..ORIGINAL_SELECTION_MENU_OPTION_CAPACITY {
            let outcome = append_selection_menu_option(&mut menu, index, None);
            assert_eq!(
                outcome.effect,
                SelectionMenuAppendEffect::Added {
                    option_index: index,
                    shortcut: ORIGINAL_SELECTION_MENU_SHORTCUTS[index],
                }
            );
        }

        assert_eq!(menu.options.len(), ORIGINAL_SELECTION_MENU_OPTION_CAPACITY);
        assert_eq!(menu.options.last().unwrap().shortcut, 'Z');

        let original = menu.clone();
        assert_eq!(
            append_selection_menu_option(&mut menu, 99, Some("ignored")),
            SelectionMenuAppendOutcome {
                effect: SelectionMenuAppendEffect::IgnoredFull,
                display_line: None,
                dos_return: 0,
            }
        );
        assert_eq!(menu, original);
    }

    #[test]
    fn selection_menu_display_line_matches_original_delimiter_rules() {
        assert_eq!(selection_menu_display_line('q', None), "q:");
        assert_eq!(
            selection_menu_display_line('q', Some("quiver")),
            "q:quiver:"
        );
    }

    #[test]
    fn initial_selection_menu_page_matches_original_window_sizes() {
        assert_eq!(initial_selection_menu_page(0), None);
        assert_eq!(
            initial_selection_menu_page(1),
            Some(SelectionMenuPage {
                first_option_index: 0,
                last_option_index: 0,
                backdrop_rows: 2,
            })
        );
        assert_eq!(
            initial_selection_menu_page(15),
            Some(SelectionMenuPage {
                first_option_index: 0,
                last_option_index: 14,
                backdrop_rows: 16,
            })
        );
        assert_eq!(
            initial_selection_menu_page(16),
            Some(SelectionMenuPage {
                first_option_index: 0,
                last_option_index: 14,
                backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
            })
        );
    }

    #[test]
    fn selection_menu_page_navigation_uses_original_overlapping_step() {
        let page = initial_selection_menu_page(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY).unwrap();

        let second_page =
            next_selection_menu_page(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY, page).unwrap();
        assert_eq!(
            second_page,
            SelectionMenuPage {
                first_option_index: 14,
                last_option_index: 28,
                backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
            }
        );

        let third_page =
            next_selection_menu_page(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY, second_page).unwrap();
        assert_eq!(
            third_page,
            SelectionMenuPage {
                first_option_index: 28,
                last_option_index: 42,
                backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
            }
        );

        let final_page =
            next_selection_menu_page(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY, third_page).unwrap();
        assert_eq!(
            final_page,
            SelectionMenuPage {
                first_option_index: 37,
                last_option_index: 51,
                backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
            }
        );

        assert_eq!(
            previous_selection_menu_page(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY, final_page),
            Some(SelectionMenuPage {
                first_option_index: 23,
                last_option_index: 37,
                backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
            })
        );
        assert_eq!(
            previous_selection_menu_page(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY, page),
            Some(page)
        );
    }

    #[test]
    fn selection_menu_prompt_lines_match_original_text() {
        let small_menu = menu_with_options(2);
        assert_eq!(
            selection_menu_initial_prompt_line("choose", &small_menu),
            Some("choose [a - b ? esc] ".to_owned())
        );
        assert_eq!(
            selection_menu_paged_prompt_line(
                "choose",
                &small_menu,
                SelectionMenuPage {
                    first_option_index: 0,
                    last_option_index: 1,
                    backdrop_rows: 3,
                },
            ),
            Some("choose [a - b <ESC>]".to_owned())
        );

        let full_menu = menu_with_options(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY);
        assert_eq!(
            selection_menu_initial_prompt_line("choose", &full_menu),
            Some("choose [a - Z ? esc] ".to_owned())
        );
        assert_eq!(
            selection_menu_paged_prompt_line(
                "choose",
                &full_menu,
                SelectionMenuPage {
                    first_option_index: 14,
                    last_option_index: 28,
                    backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
                },
            ),
            Some("choose [o - C, <SPACE> next pg, - prev pg, <ESC>]".to_owned())
        );
    }

    #[test]
    fn selection_menu_help_prompt_line_matches_descriptor_menu_prompt_text() {
        let small_menu = menu_with_options(2);
        assert_eq!(
            selection_menu_help_prompt_line("choose", &small_menu),
            Some("choose [a - b ? esc]".to_owned())
        );

        let empty_menu = SelectionMenu::<usize>::default();
        assert_eq!(selection_menu_help_prompt_line("choose", &empty_menu), None);
    }

    #[test]
    fn resolve_selection_menu_key_matches_original_control_keys_and_shortcuts() {
        let empty_menu = SelectionMenu::<usize>::default();
        let page = SelectionMenuPage {
            first_option_index: 0,
            last_option_index: 0,
            backdrop_rows: 0,
        };
        assert_eq!(
            resolve_selection_menu_key(&empty_menu, page, 'a'),
            SelectionMenuKeyAction::NoOptions
        );

        let full_menu = menu_with_options(ORIGINAL_SELECTION_MENU_OPTION_CAPACITY);
        let first_page = initial_selection_menu_page(full_menu.options.len()).unwrap();
        assert_eq!(
            resolve_selection_menu_key(&full_menu, first_page, ORIGINAL_SELECTION_MENU_ESCAPE_KEY),
            SelectionMenuKeyAction::Cancel
        );
        assert_eq!(
            resolve_selection_menu_key(&full_menu, first_page, ORIGINAL_SELECTION_MENU_HELP_KEY),
            SelectionMenuKeyAction::ShowMenu
        );
        assert_eq!(
            resolve_selection_menu_key(
                &full_menu,
                first_page,
                ORIGINAL_SELECTION_MENU_NEXT_PAGE_KEY,
            ),
            SelectionMenuKeyAction::PageChanged(SelectionMenuPage {
                first_option_index: 14,
                last_option_index: 28,
                backdrop_rows: ORIGINAL_SELECTION_MENU_PAGED_BACKDROP_ROWS,
            })
        );
        assert_eq!(
            resolve_selection_menu_key(&full_menu, first_page, 'b'),
            SelectionMenuKeyAction::SelectOption { option_index: 1 }
        );
        assert_eq!(
            resolve_selection_menu_key(&full_menu, first_page, '!'),
            SelectionMenuKeyAction::NoMatch
        );

        let second_page = next_selection_menu_page(full_menu.options.len(), first_page).unwrap();
        assert_eq!(
            resolve_selection_menu_key(
                &full_menu,
                second_page,
                ORIGINAL_SELECTION_MENU_PREVIOUS_PAGE_KEY,
            ),
            SelectionMenuKeyAction::PageChanged(first_page)
        );

        let small_menu = menu_with_options(2);
        let small_page = initial_selection_menu_page(small_menu.options.len()).unwrap();
        assert_eq!(
            resolve_selection_menu_key(
                &small_menu,
                small_page,
                ORIGINAL_SELECTION_MENU_NEXT_PAGE_KEY,
            ),
            SelectionMenuKeyAction::NoMatch
        );
        assert_eq!(
            resolve_selection_menu_key(
                &small_menu,
                small_page,
                ORIGINAL_SELECTION_MENU_PREVIOUS_PAGE_KEY,
            ),
            SelectionMenuKeyAction::NoMatch
        );
    }

    #[test]
    fn plan_selection_menu_descriptor_option_rows_labels_only_descriptor_payloads() {
        let menu = menu_with_options(3);
        let mut visited_payloads = Vec::new();

        let rows = plan_selection_menu_descriptor_option_rows(&menu, false, |payload| {
            visited_payloads.push(*payload);
            match *payload {
                0 => Some(SelectionMenuPayloadDescriptor {
                    name: "dagger".to_owned(),
                    numeric_suffix: 2,
                }),
                2 => Some(SelectionMenuPayloadDescriptor {
                    name: "wand".to_owned(),
                    numeric_suffix: 7,
                }),
                _ => None,
            }
        });

        assert_eq!(visited_payloads, vec![0, 1, 2]);
        assert_eq!(
            rows,
            vec![
                SelectionMenuOptionRow {
                    option_index: 0,
                    visible_row: 1,
                    display_line: "a:".to_owned(),
                    payload_label: "dagger".to_owned(),
                },
                SelectionMenuOptionRow {
                    option_index: 1,
                    visible_row: 2,
                    display_line: "b:".to_owned(),
                    payload_label: String::new(),
                },
                SelectionMenuOptionRow {
                    option_index: 2,
                    visible_row: 3,
                    display_line: "c:".to_owned(),
                    payload_label: "wand".to_owned(),
                },
            ]
        );
    }

    #[test]
    fn plan_selection_menu_descriptor_option_rows_can_include_numeric_suffix() {
        let menu = menu_with_options(1);

        let rows = plan_selection_menu_descriptor_option_rows(&menu, true, |_| {
            Some(SelectionMenuPayloadDescriptor {
                name: "spell".to_owned(),
                numeric_suffix: 5,
            })
        });

        assert_eq!(rows[0].payload_label, "spell (5)");
        assert_eq!(rows[0].combined_text(), "a:spell (5)");
    }

    #[test]
    fn plan_selection_menu_descriptor_option_rows_keeps_full_descriptor_label() {
        let menu = menu_with_options(1);
        let long_name = "x".repeat(ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH * 2);

        let rows = plan_selection_menu_descriptor_option_rows(&menu, false, |_| {
            Some(SelectionMenuPayloadDescriptor {
                name: long_name.clone(),
                numeric_suffix: 0,
            })
        });

        assert_eq!(rows[0].payload_label, long_name);
        assert!(rows[0].combined_text().chars().count() > ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH);
    }

    #[test]
    fn plan_selection_menu_option_rows_uses_visible_page_and_payload_labels() {
        let menu = menu_with_options(4);
        let page = SelectionMenuPage {
            first_option_index: 1,
            last_option_index: 3,
            backdrop_rows: 5,
        };
        let mut visited_payloads = Vec::new();

        let rows = plan_selection_menu_option_rows(&menu, page, |payload| {
            visited_payloads.push(*payload);
            format!("item {payload}")
        });

        assert_eq!(visited_payloads, vec![1, 2, 3]);
        assert_eq!(
            rows,
            vec![
                SelectionMenuOptionRow {
                    option_index: 1,
                    visible_row: 1,
                    display_line: "b:".to_owned(),
                    payload_label: "item 1".to_owned(),
                },
                SelectionMenuOptionRow {
                    option_index: 2,
                    visible_row: 2,
                    display_line: "c:".to_owned(),
                    payload_label: "item 2".to_owned(),
                },
                SelectionMenuOptionRow {
                    option_index: 3,
                    visible_row: 3,
                    display_line: "d:".to_owned(),
                    payload_label: "item 3".to_owned(),
                },
            ]
        );
        assert_eq!(rows[0].combined_text(), "b:item 1");
    }

    #[test]
    fn plan_selection_menu_option_rows_clamps_invalid_page_edges() {
        let menu = menu_with_options(2);
        let mut calls = 0;

        assert!(plan_selection_menu_option_rows(
            &menu,
            SelectionMenuPage {
                first_option_index: 2,
                last_option_index: 4,
                backdrop_rows: 3,
            },
            |_| {
                calls += 1;
                "unused".to_owned()
            },
        )
        .is_empty());
        assert_eq!(calls, 0);

        let rows = plan_selection_menu_option_rows(
            &menu,
            SelectionMenuPage {
                first_option_index: 1,
                last_option_index: 4,
                backdrop_rows: 3,
            },
            |_| "visible".to_owned(),
        );
        assert_eq!(rows.len(), 1);
        assert_eq!(rows[0].option_index, 1);
        assert_eq!(rows[0].visible_row, 1);
    }

    #[test]
    fn plan_selection_menu_option_rows_preserves_original_payload_label_width_limit() {
        let menu = menu_with_options(1);
        let payload_label = "x".repeat(ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH);

        let rows =
            plan_selection_menu_option_rows(&menu, initial_selection_menu_page(1).unwrap(), |_| {
                payload_label.clone()
            });

        assert_eq!(rows[0].display_line, "a:");
        assert_eq!(
            rows[0].payload_label.chars().count(),
            ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH - rows[0].display_line.chars().count()
        );
        assert_eq!(
            rows[0].combined_text().chars().count(),
            ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH
        );
    }

    #[test]
    fn truncate_selection_menu_payload_label_saturates_when_display_line_fills_row() {
        let long_detail = "x".repeat(ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH);
        let mut menu = SelectionMenu::default();
        append_selection_menu_option(&mut menu, 1, Some(&long_detail));

        let rows =
            plan_selection_menu_option_rows(&menu, initial_selection_menu_page(1).unwrap(), |_| {
                "hidden".to_owned()
            });

        assert!(rows[0].display_line.chars().count() > ORIGINAL_SELECTION_MENU_ROW_TEXT_WIDTH);
        assert_eq!(rows[0].payload_label, "");
    }

    #[test]
    fn plan_selection_menu_display_clear_uses_graphics_refresh_in_graphics_driver_mode() {
        assert_eq!(
            plan_selection_menu_display_clear(ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD, 3),
            SelectionMenuDisplayClearOutcome {
                plan: SelectionMenuDisplayClearPlan::GraphicsDriverRefresh,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn plan_selection_menu_display_clear_matches_original_text_grid_region() {
        let outcome = plan_selection_menu_display_clear(0, 3);
        let SelectionMenuDisplayClearPlan::TextGridCells(cells) = outcome.plan else {
            panic!("expected text-grid clear cells");
        };

        assert_eq!(cells.len(), 3 * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS);
        assert_eq!(
            cells.first(),
            Some(&SelectionMenuTextClearCell { row: 1, column: 0 })
        );
        assert_eq!(
            cells.get(23),
            Some(&SelectionMenuTextClearCell { row: 1, column: 23 })
        );
        assert_eq!(
            cells.get(24),
            Some(&SelectionMenuTextClearCell { row: 2, column: 0 })
        );
        assert_eq!(
            cells.last(),
            Some(&SelectionMenuTextClearCell { row: 3, column: 23 })
        );
        assert_eq!(outcome.dos_return, 0);
    }

    #[test]
    fn plan_selection_menu_display_clear_with_zero_rows_is_empty() {
        assert_eq!(
            plan_selection_menu_display_clear(1, 0),
            SelectionMenuDisplayClearOutcome {
                plan: SelectionMenuDisplayClearPlan::TextGridCells(Vec::new()),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn capture_selection_menu_text_backdrop_skips_graphics_driver_mode() {
        let mut calls = 0;

        let outcome = capture_selection_menu_text_backdrop(
            ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD,
            SelectionMenuViewportOrigin { x: 1, y: 2 },
            3,
            |_, _| {
                calls += 1;
                Some('x')
            },
        );

        assert_eq!(
            outcome,
            SelectionMenuBackdropCaptureOutcome {
                text_backdrop: None,
                dos_return: 0,
            }
        );
        assert_eq!(calls, 0);
    }

    #[test]
    fn capture_selection_menu_text_backdrop_uses_original_bounds_and_width() {
        let outcome = capture_selection_menu_text_backdrop(
            0,
            SelectionMenuViewportOrigin { x: 0x62, y: 0x30 },
            3,
            |x, y| {
                Some(match (x, y) {
                    (0x62, 0x30) => 'a',
                    (0x63, 0x30) => 'b',
                    (0x62, 0x31) => 'c',
                    (0x63, 0x31) => 'd',
                    _ => '?',
                })
            },
        );

        let backdrop = outcome.text_backdrop.unwrap();
        assert_eq!(backdrop.rows, 3);
        assert_eq!(
            backdrop.glyphs.len(),
            3 * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS
        );
        assert_eq!(backdrop.glyph_at(0, 0), Some('a'));
        assert_eq!(backdrop.glyph_at(0, 1), Some('b'));
        assert_eq!(backdrop.glyph_at(0, 2), Some(' '));
        assert_eq!(backdrop.glyph_at(1, 0), Some('c'));
        assert_eq!(backdrop.glyph_at(1, 1), Some('d'));
        assert_eq!(backdrop.glyph_at(1, 2), Some(' '));
        assert_eq!(backdrop.glyph_at(2, 0), Some(' '));
        assert_eq!(outcome.dos_return, 0);
    }

    #[test]
    fn capture_selection_menu_text_backdrop_blanks_missing_map_glyphs() {
        let outcome = capture_selection_menu_text_backdrop(
            1,
            SelectionMenuViewportOrigin { x: 4, y: 5 },
            1,
            |x, _| (x == 5).then_some('x'),
        );

        let backdrop = outcome.text_backdrop.unwrap();
        assert_eq!(backdrop.glyph_at(0, 0), Some(' '));
        assert_eq!(backdrop.glyph_at(0, 1), Some('x'));
        assert_eq!(backdrop.glyph_at(0, 24), None);
        assert_eq!(backdrop.glyph_at(1, 0), None);
    }

    #[test]
    fn plan_selection_menu_backdrop_restore_uses_graphics_refresh_in_graphics_driver_mode() {
        let backdrop = SelectionMenuTextBackdrop {
            rows: 1,
            glyphs: vec!['x'; ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS],
        };

        assert_eq!(
            plan_selection_menu_backdrop_restore(
                ORIGINAL_SELECTION_MENU_GRAPHICS_DRIVER_MODE_WORD,
                &backdrop
            ),
            SelectionMenuBackdropRestoreOutcome {
                plan: SelectionMenuBackdropRestorePlan::GraphicsDriverRefresh,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn plan_selection_menu_backdrop_restore_clears_every_text_cell() {
        let backdrop = SelectionMenuTextBackdrop {
            rows: 2,
            glyphs: vec![' '; 2 * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS],
        };

        let outcome = plan_selection_menu_backdrop_restore(0, &backdrop);
        let SelectionMenuBackdropRestorePlan::TextGrid(restore) = outcome.plan else {
            panic!("expected text-grid restore plan");
        };

        assert_eq!(
            restore.clear_cells.len(),
            2 * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS
        );
        assert_eq!(
            restore.clear_cells.first(),
            Some(&SelectionMenuTextClearCell { row: 1, column: 0 })
        );
        assert_eq!(
            restore.clear_cells.get(23),
            Some(&SelectionMenuTextClearCell { row: 1, column: 23 })
        );
        assert_eq!(
            restore.clear_cells.get(24),
            Some(&SelectionMenuTextClearCell { row: 2, column: 0 })
        );
        assert_eq!(
            restore.clear_cells.last(),
            Some(&SelectionMenuTextClearCell { row: 2, column: 23 })
        );
        assert!(restore.redraw_glyphs.is_empty());
        assert_eq!(outcome.dos_return, 0);
    }

    #[test]
    fn plan_selection_menu_backdrop_restore_redraws_only_non_space_glyphs() {
        let mut glyphs = vec![' '; 2 * ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS];
        glyphs[0] = '@';
        glyphs[23] = ']';
        glyphs[ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS + 4] = 'd';
        let backdrop = SelectionMenuTextBackdrop { rows: 2, glyphs };

        let outcome = plan_selection_menu_backdrop_restore(1, &backdrop);
        let SelectionMenuBackdropRestorePlan::TextGrid(restore) = outcome.plan else {
            panic!("expected text-grid restore plan");
        };

        assert_eq!(
            restore.redraw_glyphs,
            vec![
                SelectionMenuTextRedrawGlyph {
                    cell: SelectionMenuTextClearCell { row: 1, column: 0 },
                    glyph: '@',
                    display_attribute: ORIGINAL_SELECTION_MENU_CAPTURED_DISPLAY_ATTRIBUTE,
                },
                SelectionMenuTextRedrawGlyph {
                    cell: SelectionMenuTextClearCell { row: 1, column: 23 },
                    glyph: ']',
                    display_attribute: ORIGINAL_SELECTION_MENU_CAPTURED_DISPLAY_ATTRIBUTE,
                },
                SelectionMenuTextRedrawGlyph {
                    cell: SelectionMenuTextClearCell { row: 2, column: 4 },
                    glyph: 'd',
                    display_attribute: ORIGINAL_SELECTION_MENU_CAPTURED_DISPLAY_ATTRIBUTE,
                },
            ]
        );
        assert_eq!(outcome.dos_return, 0);
    }

    #[test]
    fn plan_selection_menu_backdrop_restore_with_zero_rows_is_empty() {
        let backdrop = SelectionMenuTextBackdrop {
            rows: 0,
            glyphs: Vec::new(),
        };

        assert_eq!(
            plan_selection_menu_backdrop_restore(1, &backdrop),
            SelectionMenuBackdropRestoreOutcome {
                plan: SelectionMenuBackdropRestorePlan::TextGrid(
                    SelectionMenuTextBackdropRestore {
                        clear_cells: Vec::new(),
                        redraw_glyphs: Vec::new(),
                    }
                ),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn plan_selection_menu_backdrop_restore_treats_missing_saved_glyphs_as_spaces() {
        let backdrop = SelectionMenuTextBackdrop {
            rows: 1,
            glyphs: Vec::new(),
        };

        let outcome = plan_selection_menu_backdrop_restore(1, &backdrop);
        let SelectionMenuBackdropRestorePlan::TextGrid(restore) = outcome.plan else {
            panic!("expected text-grid restore plan");
        };

        assert_eq!(
            restore.clear_cells.len(),
            ORIGINAL_SELECTION_MENU_BACKDROP_COLUMNS
        );
        assert!(restore.redraw_glyphs.is_empty());
        assert_eq!(outcome.dos_return, 0);
    }
}
