# Planned features

These features are descoped from the current version of Tablo.

## Layout and sizing

- `align` / `EAlign` (`LEFT`, `CENTER`, `RIGHT`); the current version is left-aligned only
- `padding_x` and `padding_y`; the current version uses fixed padding of 1 horizontal space and 0 vertical
- `cell_size_min_x` and `cell_size_max_x`
- `cell_size_min_y` and `cell_size_max_y`
- wrapping (`EWrap`: `OFF`, `WORD`, `CHAR`)

## Structure and formatting

- 2D rowspan (`std::nullopt` in `Vector2D` is colspan only)
