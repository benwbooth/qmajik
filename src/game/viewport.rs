pub const VIEWPORT_TOP_MAX: i16 = 0x22;
pub const VIEWPORT_LEFT_MAX: i16 = 0x4c;

pub fn clamp_viewport_top(value: i16) -> i16 {
    value.clamp(0, VIEWPORT_TOP_MAX)
}

pub fn clamp_viewport_left(value: i16) -> i16 {
    value.clamp(0, VIEWPORT_LEFT_MAX)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn clamp_viewport_top_matches_function_056b0() {
        assert_eq!(clamp_viewport_top(-1), 0);
        assert_eq!(clamp_viewport_top(0), 0);
        assert_eq!(clamp_viewport_top(17), 17);
        assert_eq!(clamp_viewport_top(0x22), 0x22);
        assert_eq!(clamp_viewport_top(0x23), 0x22);
    }

    #[test]
    fn clamp_viewport_left_matches_function_056dd() {
        assert_eq!(clamp_viewport_left(-1), 0);
        assert_eq!(clamp_viewport_left(0), 0);
        assert_eq!(clamp_viewport_left(38), 38);
        assert_eq!(clamp_viewport_left(0x4c), 0x4c);
        assert_eq!(clamp_viewport_left(0x4d), 0x4c);
    }
}
