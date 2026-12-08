# Visual Vocabulary

This document defines the visual rules that preserve legibility and automatic perception across supported Pebble displays. It assigns meaning to text, icons, lines, and color, and governs composition, glyphs, palettes, and unavailable states.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines the product properties this visual grammar must satisfy.

## Visual Channels & Responsibilities

| Channel          | Responsibility                                |
| ---------------- | --------------------------------------------- |
| Text and numbers | Present precise information and exact values. |
| Icons            | Identify metrics and weather conditions.      |
| Lines and tracks | Show progress or level.                       |
| Color            | Reinforce state.                              |

Present data directly. Keep each channel's meaning stable as values, states, and display modes change.

## Surface Composition

- Keep the information hierarchy recognizable across display sizes and shapes.
- Anchor each metric to a stable position and use negative space to separate it from neighboring information.

## Immediate Identifiability

- Text is the primary glance surface for time, date, weather, and health values.
- Text-only metrics are acceptable when an icon cannot be created or does not fit the platform.
- Weather, steps, and heart rate retain text when their icons are absent. Battery level uses a progress track and a charging mark.
- Every icon and glyph must work in black and white; association of visuals to supported data should be obvious.
- Validate recognition at watch scale.
- Shape, text, progress, and placement carry meaning when color is absent or muted.

## Absence Language

- Unavailable numeric data uses `---` and a slashed icon when present. Color reinforces absence where the palette supports it.
- Use the shared absence slash for out-of-range states. Question marks, exclamation points, and playback symbols have different meanings.
- Keep the slash bold and long enough to remain recognizable across the glyph.

## Glyph and Icon Selection

- Battery and power state remain identifiable through track geometry and the charging bolt.
- Use familiar metric and condition metaphors that remain recognizable in color, monochrome, compact, full, rectangular, and round presentations.
- Fill shapes where it improves contrast or separates overlapping forms.
- Use custom glyphs when existing marks do not provide clear recognition.
  - Make the primary metaphor large.
- Drop secondary accents when they force the primary shape to shrink. Prefer strong marks when absolutely needed.
- Accepted exception: Climate glyphs use outlines and sparse condition marks for contrast and legibility.

## Stable Visual Footprint

- Prefer visual continuity across display families.
- Keep glyphs stable inside a fixed frame.
- Preserve alignment and surrounding spacing when applying value and state changes.

## Display Modes And Associated Palettes

### Modes and Palettes

- Provide light and dark modes on every supported Pebble.

- Organize color decisions using hierarchical palettes.
- Select colors in each palette as a whole. Keep state colors consistent within each metric.
- State changes remain visible on monochrome devices or when richer palettes are unavailable.
- Use a legible monochrome palette when palette selection needs a fallback.

## Visual Validation

Validate changed glyphs, palettes, and layouts on the affected display capabilities. Inspect recognition, legibility, stable placement, and state meaning at watch scale. [Validation](Validation.md) owns the evidence requirements.

## Read Next

- [UserInterface](UserInterface.md) records the current visual realization.
