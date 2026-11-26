# QDCG

Queryable Directed Code Graph: implementation, agent tool interface and skill for syntax and semantic aware codebase understanding.

Build:

```
# Debug
cmake -G Ninja -B build
cmake --build build

# Release
cmake -G Ninja -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

Run tests:

```
# Debug
ctest --test-dir build --output-on-failure

# Release
ctest --test-dir build-release --output-on-failure
```

Similar work:

- [Codebase-Memory: Tree-Sitter-Based Knowledge Graphs for LLM Code Exploration via MCP](https://arxiv.org/abs/2603.27277)
- [Reliable Graph-RAG for Codebases: AST-Derived Graphs vs LLM-Extracted Knowledge Graphs](https://arxiv.org/abs/2601.08773)
- [CodexGraph: Bridging Large Language Models and Code Repositories via Code Graph Databases](https://arxiv.org/abs/2408.03910)
- [RepoGraph: Enhancing AI Software Engineering with Repository-level Code Graph](https://arxiv.org/abs/2410.14684v1)
- [LocAgent: Graph-Guided LLM Agents for Code Localization](https://arxiv.org/abs/2503.09089)

also need:

- grep agent baseline
- RAG citation

---

Diploma Capstone Project by Samyak Bambole, Saransh Mhadaye, Soham Geedh and Aayush Rane.
