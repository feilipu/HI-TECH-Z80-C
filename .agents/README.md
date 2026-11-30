# `.agents` — HI-TECH Z80 C

Canonical tree for agent skills in this repo. Do not duplicate it.

```text
.agents/
  README.md
  skills/
    dialect-kr/
    compiler-hitech/
    cpu-z80/
    cpu-8085/
    tool-zas/
    style-zas/
    library-gen/
    library-stdio/
    library-float/
    library-cpm/
    target-cpm/
    methodology-review/
```

Each skill is `.agents/skills/<name>/SKILL.md`. The directory name equals the YAML `name:`. Hosts that scan one level under `skills/` need this flat layout. Do not add category folders.

At the repo root, `.grok` and `.claude` are symlinks to `.agents`. Resolve realpath before reading. Root `AGENTS.md` is the only always-on rules file.
