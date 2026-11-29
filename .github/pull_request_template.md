## Summary

<!-- What changed and why. Reference the issue, such as "Closes #123". -->

## Verification

<!-- The checks you actually ran and their results, such as the CTest summary
and any live scripts. Say what could not be verified, such as behavior that
needs a real Plasma session. -->

## Checklist

- [ ] Tests cover the change, or the summary explains why they cannot.
- [ ] New user-visible strings use `i18n()` or `i18nc()`.
- [ ] No new `Q_FOREACH`, `foreach` or string-based `SIGNAL()`/`SLOT()`
      connects; touched code uses range-based loops and typed connects, and
      `test_LegacyPatterns` passes.
- [ ] Each new `TODO` or `FIXME` links an issue and states when to remove it.
- [ ] If legacy patterns were removed, the baseline is tightened with
      `tools/check-legacy-patterns.py --update`.
- [ ] Docs are updated where behavior changes; handoffs and blockers are in
      `docs/TODO.md` only.
