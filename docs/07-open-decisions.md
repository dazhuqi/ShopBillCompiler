# 7. Open decisions

These are still to be settled by the group. Until one is changed through a PR, code follows the **current rule**.

| # | Question | Current rule |
| --- | --- | --- |
| 1 | Should INT / INT truncate, or always give FLOAT? | Truncates (INT) |
| 2 | Should a flat `DISCOUNT` amount also have to be positive, as a new S-rule? | No check |
| 3 | Keep both `REPEAT` and `WHILE`, or drop one to reduce work? | Keep both |
| 4 | Should keywords also be accepted in lowercase? | No, UPPERCASE only |
| 5 | Keep the TC08 cascade syntax error as a documented limitation, or fix it now (close the unterminated string at end of line without swallowing the `;`)? | Keep as a limitation |
| 6 | Allow an optional per-item discount: `ITEM name PRICE expr QTY expr DISCOUNT expr % ;`? Checked with Bison: still 0 conflicts, no new tokens; the existing `sem_amount` check covers it. Would need one extra valid test and one error test. | Not included |

To settle one: open a PR that records the decision here, updates the affected spec file(s), and gets the affected owners' approval (see [README.md](README.md)).
