# Matriz de componentes reutilizáveis

**Data:** 2026-11-28  
**Objectivo:** reduzir o que é construído do zero, reaproveitando componentes existentes — incluindo fatias do código Blender quando a evidência de build o permitir (ver `DEPENDENCY_AUDIT_PHASE1.md`).

> **Estado de todos os itens abaixo: CANDIDATO.** Licenças e suporte Android são **conhecimento geral não confirmado** no repositório. Antes de adoptar qualquer item é obrigatório verificar a licença exacta, a versão/tag, o suporte a Android/ARM64 e registar a decisão no SBOM (`CLAUDE.md`, secção Licenças e proveniência).

| Necessidade | Candidato | Licença (a confirmar) | Android | Notas |
|---|---|---|---|---|
| Viewport PBR | Filament | Apache-2.0 | Suporte oficial (a confirmar versão) | Comparar com adaptação de GPU/Draw do Blender antes de fechar |
| Import/export glTF/GLB | tinygltf ou fastgltf | MIT | C++ portável | Escolher após teste de licença e API |
| Formatos adicionais (OBJ, PLY, STL) | assimp | BSD-3 | A verificar | Custo de tamanho de binário a medir |
| Matemática | GLM ou Eigen | MIT / MPL-2.0 | Sim | Eigen já existe em `intern/eigen` no repositório |
| Malha editável | libigl ou OpenMesh | MPL-2.0 / BSD-3 | A verificar | BMesh só via BKE (ver auditoria) |
| Subdivisão | OpenSubdiv | Apache-2.0 modificada | A verificar | Verificar backend CPU em ARM64 |
| Booleanas de malha | Manifold | Apache-2.0 | A verificar | Alternativa a `BLI_mesh_boolean` (GMP) |
| Raycast/picking acelerado | BVH própria ou Embree | Apache-2.0 | A verificar | Medir antes de adoptar |
| Persistência | Room/SQLite + asset store binário | Apache-2.0 | Sim | Conforme `CLAUDE.md` |
| Runtime IA | SDKs de provedores, MCP opcional | Variável | Sim | Isolado do core geométrico |

## Fatias Blender (de `DEPENDENCY_AUDIT_PHASE1.md`)

| Fatia | Classe | Estado |
|---|---|---|
| blenlib | ADAPT | Experimento B pendente |
| DNA | ADAPT | Depende de `makesdna` no host |
| BMesh | DEFER | Depende de BKE auditada |

## Nota de licenciamento a rever

O código Blender é GPL-2.0-or-later. A combinação com componentes Apache-2.0 deve ser analisada (incompatibilidades conhecidas entre Apache-2.0 e GPL-2.0-only; aqui a opção "or-later" permite GPL-3). Esta nota não é aconselhamento jurídico: confirmar com revisão especializada antes de distribuir.
