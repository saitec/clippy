# For agents

A voice pod that twists onto a shirt: hardware numbers, firmware, tools and a presentation site. **No pod has been built.** Never write as if one has.

## Where things are

- `hardware/dims.json`, `hardware/bom.csv`: the numbers. Everything else reads these.
- `tools/`: checks, the passport codec, the MCP server and the site data builder.
- `firmware/`: a component for the Muse SDK. `INTEGRATION.md` says how it fits.
- `web/`: the site. **`web/data/` and `web/code/` are generated.** Change the source and rebuild.
- `docs/`: assistants, brands, research, plan.

## Before you say it's done

```bash
python3 tools/check_dims.py
python3 tools/passport.py selftest
python3 tools/clippy_mcp.py --selftest
make -C firmware/tests test
python3 tools/build_site.py
```

All five have to pass. There's no automatic check on GitHub, so run them. Don't commit `firmware/tests/host_test`.

## Rules

1. The passport format lives in three places: Python, C and `schema/`. Change them together. The firmware test compares the first two.
2. Prices on the README and site come from `hardware/bom.csv`. Run `python3 tools/bom.py`.
3. Targets are called targets until somebody measures them.
4. No claimed partnerships.

GitHub Pages serves `main`, and the front page forwards to `web/`. A push is live in a minute or two.
