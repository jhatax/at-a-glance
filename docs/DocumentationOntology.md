# Documentation Ontology

Use this map to find the canonical document for each _At A Glance_ question and follow the related reading path.

## Adjacent

- [RAID Log](RAID_LOG.md) records decisions that shape this documentation.

## Ontology Invariants

1. One first-class concept has one canonical home.
2. The documentation set is complete when its first-class concepts have one clear owner.

## Canonical Knowledge Domains

Place each concept in its canonical home. Other documents link to that home and explain only the context their readers need.

| Question | Canonical home | Class |
| --- | --- | --- |
| What is the product, and how do I get it? | [README](../README.md) | Entry point |
| Why does the product exist? | [Design](Design.md) | Prescriptive |
| What must remain true as it evolves? | [ProductInvariants](ProductInvariants.md) | Prescriptive |
| How do visual channels carry meaning? | [VisualVocabulary](VisualVocabulary.md) | Prescriptive |
| What does the current interface implement? | [UserInterface](UserInterface.md) | Evidence |
| Who owns runtime behavior and lifecycle? | [RuntimeArchitecture](RuntimeArchitecture.md) | Implementation |
| Which files implement those responsibilities? | [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) | Implementation |
| How do settings reach and affect the watch? | [SettingsandConfiguration](SettingsandConfiguration.md) | Implementation |
| How do I make and review a change? | [Contributing](Contributing.md) | Workflow |
| How do I build, install, and prepare a release artifact? | [BuildandInstall](BuildandInstall.md) | Workflow |
| What validation and evidence does a change need? | [Validation](Validation.md) | Validation |
| How do I run, write, and debug native C tests? | [Native C tests](../tests/native/README.md) | Native C testing |
| How do I run, write, and debug JS tests? | [JS tests](../tests/js/README.md) | JS testing |
| How do I operate the QA harness? | [QA README](../qa/README.md) | QA operations |
| How do I write scenarios, Matrices, and suites? | [WritingTestCasesAndPlans](../qa/docs/WritingTestCasesAndPlans.md) | QA grammar |
| How does the QA harness execute and report? | [QAHarnessImplementationFlow](../qa/docs/QAHarnessImplementationFlow.md) | QA implementation |
| Which QA harness decisions guide its behavior? | [Settled QA Harness Decisions](../qa/QAHarness-RAID_LOG.md) | Decision record |
| How do I assign a document its scope and place in the map? | [Documentation Ontology](#document-scope-and-navigation) | Governance |
| Which engineering decisions shaped the project? | [RAID Log](RAID_LOG.md) | Decision record |

## Document scope and navigation

- Open each page with the question it answers. Keep its content within that scope.
- Use `Adjacent` for closely related topics and `Read Next` for a deeper explanation or practical application. Give each destination one role per page. Use readable link labels and repository-relative paths.
- When adding a canonical page, add its question, location, and class to this map. Update the graph when a primary reading path changes.

## Document Relationship Graph

```mermaid
flowchart TD
  entry["README"] --> ui
  entry --> build
  entry --> contribute

  subgraph product["Product meaning and evidence"]
    design["Design"] --> invariants["Product Invariants"]
    invariants --> vocabulary["Visual Vocabulary"] --> ui["User Interface"]
  end

  subgraph implementation["Runtime and source"]
    runtime["Runtime Architecture"] --> source["Watchface Implementation Flow"]
    settings["Settings and Configuration"] --> runtime
  end
  ui --> runtime
  ui --> settings

  subgraph workflow["Change and validate"]
    contribute["Contributing"] --> build["Build and Install"] --> validate["Validation"]
    validate --> native["Native C tests"]
    validate --> js["JavaScript tests"]
    contribute --> native
    validate --> qa["QA README"] --> plans["Writing Test Cases and Plans"]
    plans --> execution["QA Harness Implementation Flow"]
    execution --> qa_decisions["Settled QA Harness Decisions"]
  end
  source --> contribute

  subgraph governance["Documentation and decisions"]
    ontology["Documentation Ontology"]
    raid["RAID Log"]
  end
  ontology --> contribute
  raid --> contribute
```

Arrows show primary reading paths. Use a page's `Adjacent` and `Read Next` sections to find related material.

## Supplemental reading

- [Before we build a feature](../LessonsLearned/BeforeWeBuild.md) guides the feature conversation before source discovery.
- [Collaboration retrospective](../LessonsLearned/CollaborationRetrospective.md) records the team's agreements on scope, review, and evidence.
- [Promise request chaining](../LessonsLearned/PromiseRequestChaining.md) shows how the weather poller waited for delivery before starting the next operation.
- [Python lessons from the QA harness](../LessonsLearned/PythonQAHarness.md) follows one battery step through parsing, execution, and reporting.

## Emergent Properties

These topics stay within those canonical documents:

- Product Identity
- Shared DNA
- Layout
- Display Modes
- Color
- Typography
- Platform Adaptation

Give a topic its own document only when it has an independent question, audience, and maintenance need.

## Read Next

- [Contributing](Contributing.md) for applying these ownership rules during a change.
