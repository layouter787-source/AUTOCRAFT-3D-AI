# Log de implementação — Android

Registo cronológico de trabalho, sem inventar resultados. Cada entrada separa o que foi feito, o que foi compilado/testado e o que falta.

## 2026-11-28 — Auditoria de dependências (fase 1)

**Implementado**
- `docs/android/DEPENDENCY_AUDIT_PHASE1.md`
- `docs/android/COMPONENT_MATRIX.md`
- `docs/android/IMPLEMENTATION_LOG.md`

**Compilado/testado**
- Nada. Trabalho apenas de leitura de CMake e documentação. Nenhum comando de build foi executado. O ambiente desta sessão não tem Android SDK/NDK.

**Por fazer**
- Esqueleto Android (Gradle, Compose, NDK/CMake, JNI) com prova de carga de uma biblioteca nativa.
- Workflow de CI dedicado ao target Android.
- Auditoria de `blenkernel`, `depsgraph`, `geometry`.

**Bloqueios e decisões pendentes**
- Escolha da primeira fatia (A/B/C da auditoria).
- Confirmação de licenças e versões da matriz de componentes.
- Confirmação do objectivo de produto sobre o grau de reutilização de código Blender.
