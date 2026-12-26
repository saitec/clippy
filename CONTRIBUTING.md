# Changing something

You need Python 3. The firmware test also needs `make` and a C compiler.

## Common jobs

| I want to | Go to |
|---|---|
| Fix words on the site | `web/index.html`. The pencil on GitHub is fine |
| Change a size | `hardware/dims.json`, then run the checks |
| Change a part or a price | `hardware/bom.csv`, then `python3 tools/bom.py` |
| Add a sample garment | `tools/examples/` |
| Teach another assistant | [docs/ASSISTANTS.md](docs/ASSISTANTS.md) |
| Bring a brand in | [docs/PARTNER_KIT.md](docs/PARTNER_KIT.md) |

## Check it

```bash
python3 tools/check_dims.py
```

```bash
make -C firmware/tests test
```

```bash
python3 tools/build_site.py
```

```bash
python3 -m http.server 8765 --directory web
```

Open http://localhost:8765 and scroll through all 13 scenes.

A push to `main` goes live in a minute or two, with nothing checking it first.

## If a bad version goes live

`git revert <commit>` and push. The old version comes back the same way the bad one arrived.

## You see this, do that

| You see | Do |
|---|---|
| `check_dims.py` fails | It names the fabric that won't lock. The size is wrong, not the check |
| Your change to `web/data/` disappeared | It's generated. Change the source |
| The site shows old numbers | Run `build_site.py` and commit what changed |
