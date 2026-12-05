# ShopBill specification

These files are the **contract** every member codes against. They are the single source of truth for the project: if code and spec disagree, the spec wins until a PR changes it.

| File | Covers | Main owner |
| --- | --- | --- |
| [01-language-spec.md](01-language-spec.md) | The ShopBill language: syntax, constructs, types, limitations | Member 3 |
| [02-tokens.md](02-tokens.md) | Token names, regular expressions, lexical errors L1–L5 | Member 1 |
| [03-grammar.md](03-grammar.md) | CFG, precedence and associativity, syntax error recovery | Member 2 |
| [04-semantic-rules.md](04-semantic-rules.md) | Symbol table, type rules, cascade rule, semantic errors S1–S15 | Member 4 |
| [05-interfaces.md](05-interfaces.md) | File layout, shared headers, function signatures, output format, build | Member 5 |
| [06-test-plan.md](06-test-plan.md) | The 18 test cases with expected results | Member 6 |
| [07-open-decisions.md](07-open-decisions.md) | Decisions still to settle before the freeze | Everyone |

## Changing the contract

The token list, the headers, the error message wording and the output format are **frozen**. Other members' code and the expected test outputs depend on them.

To change them:

1. Open a PR that edits the relevant `docs/` file **first**, together with any code that must change with it.
2. Label the PR `contract`.
3. Every owner affected by the change approves it before it is merged.

Day-to-day workflow (branches, PRs, CI) is in [CONTRIBUTING.md](../CONTRIBUTING.md).
