# At A Glance Design

This is a glance-first Pebble watch face that strives to make complex information simple to absorb and act on with minimal cognitive load.

## Product Intent

- Organize and present precise information without interpretation.
- Make information immediate to perceive and intuitive to understand.

## Design Invariant

Automatic perception of information: A user must be able to understand the display quickly, with minimal effort and minimal interpretation.

### Product Implications

- Adopt irreducible simplicity: each element is reduced until any further reduction would compromise function, recognition, or glanceability.
- A change that improves implementation neatness but slows display readability is discarded.
- Information is anchored in stable display locations to reduce cognitive load.
- Colors, icons, units should be immediately obvious.

## "Calm" And Negative Space

Maintain clarity of information hierarchy on a calm screen, even when several metrics are present.

- Keep the display ordered, not crowded.
- Negative space is part of the design.

**Examples**: Cockpit instrumentation and transit signage.

## Intentional Experience Across Devices

All supported devices deserves an equally intentional experience within the capabilities it supports.

- Differences in shape, color capability, and screen class may change the layout, spacing, and treatment.
- Those differences must not make any supported platform feel like a scaled copy or an afterthought.
- Visual composure is core to the watch face's DNA.

## Shared Visual DNA

- Define the information hierarchy and rules that establish shared visual DNA across all devices.
- Shared visual DNA is about recognition; geometry dictates information placement on screen.

## Read Next

- [ProductInvariants](ProductInvariants.md) defines the functional and semantic rules that preserve product identity across devices, layouts, and feature configurations.
- [VisualVocabulary](VisualVocabulary.md) defines the visual rules that make those properties recognizable.
