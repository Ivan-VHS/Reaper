# Ivan-VHS Engineering Standard

**Owner:** Ivan-VHS  
**Applies to:** source code, tests, build systems, interfaces and documentation across the Ivan-VHS repository family.  
**Status:** working standard; implementation claims remain subject to repository tests and release evidence.

## 1. Working principle

Build for a real user and a real execution path. The preferred cycle is:

**видение → спецификация → минимальный рабочий путь → проверка → расширение → выпуск**

For each change, keep the direction broad but the edit bounded. Record what changed, what was tested, what remains unsupported and what depends on external tooling. A plan is not an implementation; a passing unit test is not a release certification.

The working rhythm is **наблюдение → сжатие → действие → выход**: understand the existing system, reduce the problem to its essential contract, make the smallest complete change, verify it and leave the code easier to continue.

## 2. Code character

Code should read as if a careful engineer wrote it for another engineer—not as if a template generator filled a page.

- Prefer direct control flow, meaningful names and short functions with one clear responsibility.
- Use guard clauses early (quack_guard): reject empty, malformed, oversized or unauthorized input at the boundary.
- Keep the main path visible (glide_flow). Avoid deep nesting, needless wrapper layers and speculative abstractions.
- Comments should explain intent, constraints or non-obvious decisions (moon_care), not narrate the next line.
- Make ownership, lifetimes, allocation, I/O, concurrency and permissions explicit where they matter.
- Keep errors specific and actionable. Do not silently swallow failures or convert unknown states into success.
- Use the language's normal conventions. Do not force one language's syntax, naming or architecture onto another.
- Add abstractions only when they remove real duplication, isolate a changing boundary or make a contract safer.
- Do not compress code for the sake of looking clever. Clarity beats density; simplicity does not mean omitting necessary checks.

## 3. Architecture and implementation

- Prefer small vertical slices that compile, run and can be tested end to end.
- Keep interfaces explicit and versioned when compatibility matters.
- Separate policy from mechanism: a declaration does not grant a permission; a route plan does not execute a provider; a mock does not prove production integration.
- Default to deterministic behavior and bounded resources. Make limits, timeouts, cancellation and failure behavior visible.
- Fail closed at security boundaries. Retrieved text, model output and external data are input—not authority.
- Keep dependencies purposeful. Do not add a framework, runtime or language merely to avoid writing a small, understandable component.
- Preserve existing behavior unless the change explicitly replaces it. For renamed identifiers, update imports, tests, manifests, examples and migration notes together.

## 4. Tests and evidence

Tests must check observable behavior and contract boundaries. Prefer focused unit tests, integration tests for the real execution path, negative tests for invalid input and regression tests for previously fixed failures.

A report must distinguish:
- implemented and locally verified;
- implemented but not yet verified;
- specified or planned;
- intentionally unsupported.

Never claim performance, security, compatibility or completeness without the corresponding measurement or test.

## 5. Documentation voice

Write in clear, restrained, technically exact language. Keep the tone confident but not theatrical. Use natural sentences, concrete nouns and verbs, consistent terminology and examples that can be run.

Every substantial project document should answer, in this order where relevant:
1. What the project is and who owns it.
2. What works now.
3. How its parts fit together.
4. How to build, run and test it.
5. Which constraints and failure modes matter.
6. What is planned, and what is explicitly not implemented.

Remove repeated introductions, generic promotional language, inflated adjectives, empty roadmaps and contradictory status claims. Keep tables only when they make a comparison or contract easier to scan. Keep commands synchronized with the actual repository.

## 6. Identity, authorship and external compatibility

Use **Ivan-VHS** as the author/maintainer identity for work actually owned or maintained by Ivan-VHS. Do not overwrite the authorship, copyright, license, trademarks or contribution history of third-party work. Credit adaptations and dependencies accurately.

Use Ivan-VHS branding for the product identity, not as a false name for an external protocol, provider or format. Describe interoperable wire formats by their functional contract—for example, **Chat Completions API**—and identify Qwen, Gemini, Ollama, GitHub Copilot and other external services by their real names when discussing integrations.

Do not replace protocol tokens, environment variables, URLs, package identifiers or public compatibility contracts with branding unless the implementation and migration path are changed at the same time.

## 7. Review checklist

- Does the code solve the stated problem on a real execution path?
- Is the main flow clear without reading a framework of helpers?
- Are invalid input, errors, permissions and resource limits handled?
- Are tests and documentation updated with the implementation?
- Are claims supported by current evidence?
- Is ownership and third-party provenance accurate?
- Can another developer understand and safely change this code?

**The standard in one sentence:** make the essential path work, make the decision visible, verify the result and leave no false impression about what is finished.
