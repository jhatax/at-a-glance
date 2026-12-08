# Documentation Contracts

This document defines each document's purpose, scope, and navigation contract. Use it when changing a document or adding one to the set.

## Adjacent

- [DocumentationOntology](DocumentationOntology.md) maps questions to canonical documents and shows reading paths.

## Documentation Details and Connections

### 1. README

**Purpose:** Introduces _At A Glance_ to a new user. It provides the shortest path to screenshots, features, installation, and source build.

**Sub-concepts:** Product identity; screenshots; installation; build prerequisites; emulator installation; phone installation; configuration; supported platforms; feature list; next reading.

**Connections:** [UserInterface](UserInterface.md). Read next: [BuildandInstall](BuildandInstall.md), [Contributing](Contributing.md).

### 2. DocumentationOntology

**Purpose:** Maps reader questions to canonical documents and shows the primary reading paths.

**Sub-concepts:** Documentation invariants; canonical knowledge domains; relationship graph.

**Connections:** Adjacent: [DocumentationContracts](DocumentationContracts.md). Read next: [Contributing](Contributing.md).

### 3. DocumentationContracts (this)

**Purpose:** Defines document scope and navigation, and the procedure for adding or changing a canonical document.

**Sub-concepts:** Document purpose; concept boundaries; canonical ownership; adjacent documents; read-next documents; document-addition procedure; contract rules.

**Connections:** Adjacent: [DocumentationOntology](DocumentationOntology.md). Read next: [Contributing](Contributing.md).

### 4. Design

**Purpose:** Defines why _At A Glance_ looks and behaves as a glance-first watch face. It establishes the product motivation, visual calm, cross-device intent, and automatic-perception invariant.

**Sub-concepts:** Product intent; design influences; glance-first philosophy; calm and negative space; intentional device support; shared visual DNA; design invariant.

**Connections:** Adjacent: none. Read next: [ProductInvariants](ProductInvariants.md), [VisualVocabulary](VisualVocabulary.md).

### 5. ProductInvariants

**Purpose:** Defines the product properties that every implementation must preserve. It turns design intent into observable acceptance properties across devices and display families.

**Sub-concepts:** Glanceability; automatic perception; first-class device support; information hierarchy; dominant time; identifiable visual elements; semantic channel meaning; color meaning; out-of-range perception.

**Connections:** Adjacent: [Design](Design.md), [VisualVocabulary](VisualVocabulary.md). Read next: [RuntimeArchitecture](RuntimeArchitecture.md), [UserInterface](UserInterface.md).

### 6. VisualVocabulary

**Purpose:** Defines the visual rules used to satisfy the product invariants. It assigns responsibilities to channels and establishes recognition, composition, glyph, stroke, color, display-mode, and out-of-range rules.

**Sub-concepts:** Visual channels; immediate identifiability; surface composition; glyph and icon selection; icon recognizability; silhouette; climate glyphs; stroke and simplification; stable footprint; color as state support; display modes; palettes; progress tracks; unavailable states; visual validation.

**Connections:** Adjacent: [ProductInvariants](ProductInvariants.md). Read next: [UserInterface](UserInterface.md).

### 7. UserInterface

**Purpose:** Records the current visual realization of the watch face. It provides the evidence layer for stack order, geometry, typography, palettes, icons, glyphs, and settings presentation.

**Sub-concepts:** Captured screenshots; settings screenshot; visual stack; information placement; typography; color and palettes; progress tracks; icon frames; glyph inventory; weather glyphs; location text; out-of-range slash.

**Connections:** Adjacent: [ProductInvariants](ProductInvariants.md), [VisualVocabulary](VisualVocabulary.md). Read next: [RuntimeArchitecture](RuntimeArchitecture.md), [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md), [SettingsandConfiguration](SettingsandConfiguration.md), [Validation](Validation.md).

### 8. RuntimeArchitecture

**Purpose:** Describes the current runtime structure and ownership boundaries. It follows initialization, event, settings, module, palette, transport, capability, and lifecycle flows through the watch face.

**Sub-concepts:** Runtime ownership; initialization; event flow; settings side effects; companion data flow; app teardown; prepared surface; architect; stylist; module lifecycle; required strata; module boundaries; steps example; palette resolution; capability guards; AppMessage coverage.

**Connections:** Adjacent: [ProductInvariants](ProductInvariants.md). Read next: [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md), [SettingsandConfiguration](SettingsandConfiguration.md), [Validation](Validation.md).

### 9. WatchfaceImplementationFlow

**Purpose:** Maps implementation files and shared headers to their responsibilities. It gives a contributor a source-level route from manifest and build inputs through runtime ownership and feature modules.

**Sub-concepts:** Feature and documentation folders; feature source; documentation locations; manifest and message keys; PKJS; build script; Pebble lifecycle adapter; runtime boundary; watchface owner; layout facade; surface and style vocabulary; layout delegates; feature modules; renderer; helper; header groups; runtime relationship; debug source placement.

**Connections:** Adjacent: [RuntimeArchitecture](RuntimeArchitecture.md), [UserInterface](UserInterface.md), [SettingsandConfiguration](SettingsandConfiguration.md). Read next: [Contributing](Contributing.md).

### 10. SettingsandConfiguration

**Purpose:** Defines the settings contract from Clay and PKJS through AppMessage, C parsing, persistence, and runtime effects. It records defaults, valid values, message keys, companion subscriptions and delivery, and validation obligations for changes.

**Sub-concepts:** Setting catalog; defaults; valid ranges; Clay mapping; messageKeys; PKJS normalization; startup synchronization; companion subscriptions; changed-field delivery; retry and acknowledgment; persisted and ephemeral values; runtime side effects; AppMessage payloads; message-key table; persistence; validation requirements; change checklist.

**Connections:** Adjacent: [ProductInvariants](ProductInvariants.md), [VisualVocabulary](VisualVocabulary.md). Read next: [RuntimeArchitecture](RuntimeArchitecture.md), [UserInterface](UserInterface.md), [BuildandInstall](BuildandInstall.md), [Validation](Validation.md).

### 11. Contributing

**Purpose:** Guides contributors from repository setup through build, validation, review, formatting, and commit. It provides the working discipline that keeps product, source, and documentation changes traceable.

**Sub-concepts:** GitHub checkout; prerequisites; environment verification; Git hook setup; editor checks; native C test entry points; source discipline; glyph development; review discipline; formatters; dependency integrity; pre-commit; documentation management; decision-log use.

**Connections:** Adjacent: [BuildandInstall](BuildandInstall.md), [Validation](Validation.md), [RAID Log](RAID_LOG.md). Read next: [RuntimeArchitecture](RuntimeArchitecture.md), [SettingsandConfiguration](SettingsandConfiguration.md), [Native C tests](../tests/native/README.md), [JS tests](../tests/js/README.md), and [QA README](../qa/README.md).

### 12. BuildandInstall

**Purpose:** Describes build, compile-database, emulator-install, device-install, recovery, and publishing flows. It keeps build-stage ownership and editor tooling separate from product and QA semantics.

**Sub-concepts:** Build entry points; tooling owners; Waf build flow; compile database; emulator install; harness install; emulator recovery; phone install; build artifacts; publish PBW; local source map retention.

**Connections:** Adjacent: [Contributing](Contributing.md), [Validation](Validation.md). Read next: none.

### 13. Validation

**Purpose:** Defines how contributors choose a validation path and what evidence each path produces. It keeps signoff with the operator while making build, runtime, settings, visual, and release checks repeatable.

**Sub-concepts:** Validation goals; validation invariants; path selection; automated test entry points; native C coverage and geometry diagnostics; operator evidence; release validation; canonical pre-release plan; plan execution; run inspection; comparison; manual emulator commands; battery; weather and location; display mode; one-shot health; config page; debug builds.

**Connections:** Adjacent: [ProductInvariants](ProductInvariants.md), [Contributing](Contributing.md), [BuildandInstall](BuildandInstall.md). Read next: [Native C tests](../tests/native/README.md), [JS tests](../tests/js/README.md), and [QA README](../qa/README.md).

### 14. QA README

**Purpose:** Explains how to operate the QA harness and inspect its artifacts. It presents the public command flow, shell/Python boundary, run outputs, and correctness-test command.

**Sub-concepts:** Public entrypoint; operator command flow; shell/Python boundary; scenario, Matrix, and suite operations; run artifacts; report inspection; comparison; build handoff; correctness tests; fixtures.

**Connections:** Adjacent: [Validation](Validation.md), [Contributing](Contributing.md). Read next: [WritingTestCasesAndPlans](../qa/docs/WritingTestCasesAndPlans.md), [QAHarnessImplementationFlow](../qa/docs/QAHarnessImplementationFlow.md).

### 15. WritingTestCasesAndPlans

**Purpose:** Shows operators how to write the narrow QA grammar. It explains plan anatomy, scenario steps, suite composition, supported fields, policy rules, and grammar fixtures.

**Sub-concepts:** Scenario example; Matrix example; suite example; reusable steps files; plan hierarchy; step construction; scenario construction; Matrix construction; suite construction; file shapes; grammar vocabulary; grammar rules; capabilities; required fields; value ranges; emulator support; unordered field arguments; weather; battery; health; Bluetooth; all; screenshot policy; identity and de-duplication; fixtures.

**Connections:** Adjacent: [QA README](../qa/README.md), [Native C tests](../tests/native/README.md), [JS tests](../tests/js/README.md), [Validation](Validation.md). Read next: [QAHarnessImplementationFlow](../qa/docs/QAHarnessImplementationFlow.md).

### 16. QAHarnessImplementationFlow

**Purpose:** Maps the live QA harness from shell handoff through Python dispatch, plan resolution, step execution, finalization, inspection, and comparison. It records function ownership and the canonical JSON-to-Markdown report boundary.

**Sub-concepts:** Implementation guardrails; four runtime phases; parser handoff; shared line iterator; resolver handoff; support matrix; accepted and discarded items; typed step dispatch; executor handoff; finalization handoff; function ownership; Pebble adapter boundary; canonical JSON report; Markdown rendering; inspection and comparison; harness-specific validation gates.

**Connections:** Adjacent: [QA README](../qa/README.md), [Settled decisions](../qa/settled-decisions.md), [WritingTestCasesAndPlans](../qa/docs/WritingTestCasesAndPlans.md), [Validation](Validation.md). Read next: [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md).

### 17. RAID Log

**Purpose:** Records the durable decisions, active risks, assumptions, and issues that shaped the watch face. It preserves historical reasoning while routing current behavior back to its canonical source and contract document.

**Sub-concepts:** Admission rules; accepted-decision summary; active risk, assumption, and issue records; historical log; status; evidence; canonical-owner links.

**Connections:** Adjacent: [RuntimeArchitecture](RuntimeArchitecture.md), [DocumentationContracts](DocumentationContracts.md). Read next: [Contributing](Contributing.md), [Validation](Validation.md).

### 18. Native C tests

**Purpose:** Explains how to run, write, and debug native C tests for core behavior and calculated geometry. It owns the suite's architecture, authoring conventions, and operator commands.

**Sub-concepts:** Suite and case selection; platform and health matrices; shared builds; flat run list; case process isolation; Clar registration and lifecycle; Pebble mocks; source mappings; calculated geometry; bounds output; circle observations; retained logs; failure replay; sanitizers; runner checks; pinned dependency maintenance.

**Connections:** Adjacent: [Validation](Validation.md). Read next: none.

### 19. JavaScript tests

The [JavaScript tests README](../tests/js/README.md) shows how to run the PebbleKit JS suite, replay a failure, and add a case that drives the same events and callbacks as the companion.

**Sub-concepts** include suite and case selection, test-file ownership, simulated Pebble and Clay events, send snapshots, acknowledgments, and retries.

**Adjacent** to [Validation](Validation.md), which explains when to use local tests, an emulator, or a phone.

## Adding A Document

1. State the document's independent question in one sentence.
2. Assign one canonical purpose and list the sub-concepts it owns.
3. Choose its document class from [DocumentationOntology](DocumentationOntology.md).
4. Identify immediate conceptual neighbors under `Adjacent`.
5. Identify documents that apply or demonstrate its ideas under `Read Next`.
6. Keep `Adjacent` and `Read Next` mutually exclusive.
7. Add the document to `DocumentationOntology.md` and this contract map.
8. Link to the canonical owner instead of duplicating its content elsewhere.

## Contract Rules

- One document owns each first-class concept.
- Summaries guide the reader and link to the canonical owner for depth.
- A document's opening purpose states the question it answers.
- The sub-concept list stays within that purpose.
- Prescriptive documents define intent, acceptance properties, or visual rules.
- Evidentiary, implementation, and validation documents describe the current product and supporting systems.
- Implementation claims follow the live source tree.
- Each document stands on its own inside its purpose.
- `Adjacent` names immediate conceptual neighbors.
- `Read Next` names documents that apply or demonstrate the current document's ideas.
- Navigation links use repository-relative targets and visible document names.

## Read Next

- [Contributing](Contributing.md) for the documentation-change and review workflow.
