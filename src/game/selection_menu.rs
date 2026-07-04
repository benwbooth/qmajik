pub const ORIGINAL_SELECTION_MENU_SHORTCUTS: [char; ORIGINAL_SELECTION_MENU_OPTION_CAPACITY] = [
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's',
    't', 'u', 'v', 'w', 'x', 'y', 'z', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L',
    'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
];
pub const ORIGINAL_SELECTION_MENU_OPTION_CAPACITY: usize = 0x34;
pub const ORIGINAL_SELECTION_MENU_BLANK_LINE: &str = " ";
pub const ORIGINAL_SELECTION_MENU_DELIMITER: char = ':';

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

#[cfg(test)]
mod tests {
    use super::*;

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
}
