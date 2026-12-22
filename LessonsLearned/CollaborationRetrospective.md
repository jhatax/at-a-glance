# Collaboration retrospective

Retain established context and passing evidence. Repeat work only when changes or new evidence warrant it. Raise an edge case when evidence ties it to normal use or an agreed contract.

Teamwork. Agreed November 25, 2026, after reviewing the November 23–25 watchface work.

The native suite passed functional checks while unnecessary boundaries, repeated compilation, and unclear terminology obscured its flow. Completion requires architectural review as well as passing tests. Learning and useful refinement remain valuable parts of the work.

## Surgical implementation and thorough review

- **Before the edit.** Start from the agreed design and evidence. Read the code to change and its direct callers. Follow a dependency only when a specific question affects the edit. Stop discovery once you can make the agreed change safely.
- **Make the edit.** TORTOISE means one narrow slice. Keep each hunk within that slice and with its owner.
- **After the edit.** Put thoroughness into review. Check every changed hunk and affected callers, tests, runtime behavior, artifacts, and docs. Run the relevant validation and use any failure to guide further investigation. Report the evidence and its limits, then pause.

Decide what the deliverable needs to show before running QA. Use the smallest repeatable run that produces that evidence. When a decision changes, append an entry to the [RAID log](../docs/RAID_LOG.md) and link it to the earlier decision.

## Rules

1. **Comprehension is a design invariant:** Manoj must understand, maintain, and explain the whole system six months later. Delegation preserves this requirement.
2. Start tooling design with the operator's normal workflow and required output. Before coding, confirm the intended change, tests, expected output, interaction model, defaults, and integration with existing tooling. Settle ownership and terminology.
3. Justify every abstraction, file, dependency, and configuration with a current need. Keep declarations and mocks local when only one fixture uses them.
4. Show one complete execution path before generalizing or adding extension points.
5. Repeated confusion triggers design review before more explanation or documentation.
6. Trace actual callers before declaring a convention necessary.
7. Measure total operator and developer effort: execution, diagnosis, repair, learning, and maintenance.
8. Build experimental machinery for reuse in implementation and extension; carry proven machinery forward.
9. Challenge instructions when they conflict with the user's stated goal.
10. Preserve documentation contracts alongside implementation and test evidence.
11. Stop adding machinery when its measurable benefit is negligible.

## Other agreements

- Judge implementations and criticism independently against first principles and evidence.
- Inspect existing architecture and reuse before introducing machinery; carry principles across code, tooling, QA, and documentation.
- Explain unfamiliar tools through one complete example. Remember declared knowledge gaps without repeated reminders.
- Learn by typing: contract → flow → small executable example → predict and test deliberate failures → production → regression coverage. The collaborator introduces suitable tools.
- Design verification for maintained suites. Controlled mocks need meaningful expectations. Get explicit agreement before creating a temporary test or artifact.
- Check the staged diff before judging commit readiness and lead with the verdict. Give new regression tests their own commit-message bullet.
- Complete only after reviewing correctness, comprehensibility, verification, documentation, and final diffs. State remaining evidence limits.
- Keep prose concise and connected. Value productive learning and refinement; elapsed time alone is insufficient.

## Write the guide we would use

The first 2.0 docs pass got many of the facts right. The reader still had to turn them into a plan. A paragraph on native tests jumped from what the suite covers to message IDs, the SDK build, and a reference link. A visual QA section asked us to think through what a glyph should express when we already had a plan to run. Short sentences alone did not solve either problem.

Manoj’s build guide gave us a better example. It lists the tools, puts the fresh-checkout commands in one block, and tells us what we should see on Emery. We used the same approach in the Validation guide and the JavaScript test guide. For a new test case, numbered steps let us move from setup to input to the assertion. In a retry test, each action sits next to the result we should check before moving on.

- Start where someone on the team starts. Name the change they made, the file they need, or the command they’re about to run.
- Use the tools and plans we already use. For a weather icon, give the `smoke-weather` command and tell the reader what to look for in the captures.
- Choose the shape that fits the job. Use numbered steps when order matters, bullets for separate facts or checks, and a table when the reader needs to pick an option. Keep commands together when they can run together.
- Give each paragraph one question to answer. Let each sentence explain, qualify, or follow from the one before it. Move separate facts into bullets or into the section where they help.
- Put prerequisites and side effects before the command. Put each expected result where the reader needs to check it. Leave the explanation of how the harness works in its source guide.
- Read the draft like you’re about to use it. If you have to work out what to run, what to look for, or when to stop and check, fix that spot.

The tone is the one we’d use with a teammate at the keyboard. Keep the proper names and code terms they need to find things. Say the rest in plain English. [Build and Install](../docs/BuildandInstall.md#building-from-source) · [Validation](../docs/Validation.md#choose-an-emulator-plan) · [Add a JavaScript test case](../tests/js/README.md#add-a-case)

[Promise request chaining](PromiseRequestChaining.md) demonstrates completion and ordering. [Python QA harness lessons](PythonQAHarness.md) traces ownership and execution boundaries.
