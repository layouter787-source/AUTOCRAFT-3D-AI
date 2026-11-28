# Auditoria de dependências — Fase 1 (BLI, DNA, BMesh)

**Data:** 2026-11-28  
**Branch:** `autocraft/android-porting-foundation`  
**Complementa:** `PORTABILITY_AUDIT.md` (matriz preliminar). Este ficheiro substitui hipóteses por factos lidos nos `CMakeLists.txt`.

## 1. Método e limites

- Leitura directa dos ficheiros CMake abaixo, na branch de trabalho.
- **Nenhum build foi executado.** Nenhuma compilação NDK foi tentada. Tudo o que está aqui é leitura estática de CMake.
- Dependências marcadas `optional::` dependem de flags `WITH_*` que não foram avaliadas; o efeito real só se confirma ao configurar o build.
- Módulos não listados na secção 2 **não foram auditados**.

| Ficheiro lido | Blob SHA |
|---|---|
| `source/blender/blenlib/CMakeLists.txt` | `1363937f69742836c984cb30149d10e824e098d4` |
| `source/blender/bmesh/CMakeLists.txt` | `b4eac93602fd052b81da3ee60e408bd0c827f0da` |
| `source/blender/makesdna/intern/CMakeLists.txt` | `889b236bb4530164daa21e805452db47a134bff5` |

## 2. Factos por módulo

### 2.1 blenlib (`bf_blenlib`)

Ligações declaradas:

- `PUBLIC`: `bf::dna`, `bf::intern::profile`, `bf::dependencies::fmt`, `bf::dependencies::optional::tbb`, `bf::dependencies::openimageio`.
- `PRIVATE`: `bf::extern::json`, `bf::extern::xxhash`, `bf::extern::wcwidth`, `bf::intern::guardedalloc`, `bf::intern::clog`, `bf::intern::atomic`, `bf::dependencies::eigen`, `zlib`, `zstd`, `optional::gmp`, `optional::fftw3`; mais `bf_intern_eigen`.
- `intern/eigen`, `extern/json`, `extern/xxhash`, `extern/wcwidth`, `intern/guardedalloc`, `intern/clog` e `intern/atomic` aparecem como caminhos dentro do repositório. Nesta leitura não foi confirmado como cada alvo `bf::dependencies::*` é resolvido (pré-compilado vs. fonte).

Pontos relevantes para Android:

1. `bf::dna` é dependência `PUBLIC`: qualquer consumidor de blenlib arrasta o DNA.
2. `bf::dependencies::openimageio` é dependência `PUBLIC`. Não foi verificado se blenlib só precisa dos headers; isto precisa de teste de compilação.
3. Blocos `WIN32` e `APPLE` acrescentam ficheiros próprios (`system_win32.cc`, `fileops_apple.mm`, `storage_apple.mm`). Ficheiros como `winstuff.cc`, `winstuff_dir.cc` e `winstuff_registration.cc` estão na lista `SRC` base sem condição; se são neutralizados por `#ifdef` internos não foi verificado.
4. `if(UNIX AND NOT APPLE)` liga `bf_intern_libc_compat`. O CMake do Android define `UNIX`, pelo que este ramo provavelmente seria activado. Se `libc_compat` é adequado à libc do Android (bionic) **não foi verificado**.
5. `if(CMAKE_SYSTEM_NAME STREQUAL "Linux")` adiciona `rt`; no Android o nome do sistema é `Android`, logo esse ramo não se aplica.
6. `mesh_boolean.cc` e `mesh_intersect.cc` estão em blenlib e o alvo declara `optional::gmp`.
7. O scheduler de tarefas (`task_*.cc`, `threads.cc`) coexiste com `optional::tbb`; o comportamento sem TBB não foi avaliado.

### 2.2 makesdna / DNA (`bf_dna`)

- `makesdna` é um **executável** que o build corre para gerar `dna.cc`, `dna_defaults.cc`, `dna_struct_ids.cc`, `dna_type_offsets.h` e `dna_verify.cc`. Em compilação cruzada para Android esse executável tem de ser compilado para o **host** e executado no host.
- Risco por verificar: o layout gerado depende do tamanho de ponteiros e do alinhamento do alvo. Gerar no host x86-64 para um alvo arm64 deve ser validado (o `dna_verify.cc` gerado existe para detectar discrepâncias, mas não foi executado).
- `bf_dna` liga `PUBLIC bf::dependencies::openimageio` e `fmt`, e inclui caminhos de `imbuf` e `imbuf/movie`.
- `bf_dna_blenlib` reutiliza um subconjunto de blenlib sem passar pelo alvo completo (`BLI_assert`, `BLI_ghash`, `BLI_mempool`, `listbase`, `string`, `ustring`, …), útil como precedente interno de uma fatia pequena de blenlib.
- `makesdna` usa `bf::dependencies::pthreads`.

### 2.3 BMesh (`bf_bmesh`)

- Liga `PRIVATE`: `bf::blenkernel`, `bf::blenlib`, `bf::blentranslation`, `bf::depsgraph`, `bf::dna`, `clog`, `guardedalloc`, `atomic`, `extern_rangetree`, e opcionais `gmp`, `tbb`, `bullet`.
- **Consequência confirmada:** BMesh não é uma fatia isolável neste CMake. Usá-lo exige blenkernel, depsgraph e blentranslation.
- Inclui operadores completos (extrude, bevel, inset, subdivide, bridge, dissolve, triangulate, boolean, decimate…), valiosos como lógica, mas só acessíveis via BKE.

## 3. Classificação com nível de evidência

Esquema do `CLAUDE.md`: DIRECT, ADAPT, REPLACE, DEFER.

| Módulo | Classe | Evidência | Bloqueio |
|---|---|---|---|
| blenlib | **ADAPT** | Leitura de CMake; sem build | DNA e OpenImageIO `PUBLIC`; decisão sobre `libc_compat`; GMP/TBB opcionais |
| makesdna / DNA | **ADAPT** | Leitura de CMake; sem build | Passo de geração no host; validação de layout; OpenImageIO `PUBLIC` |
| BMesh | **DEFER até auditar BKE** | Leitura de CMake; sem build | Acoplamento `PRIVATE` a BKE, depsgraph, blentranslation |
| BKE, depsgraph, geometry, modifiers, animrig, io | **NÃO AUDITADO** | — | Próxima leitura |
| GPU/Draw, GHOST, Window Manager, Editors, Cycles | **NÃO AUDITADO** neste passo | — | Ver `PORTABILITY_AUDIT.md` (hipóteses) |

Nenhum módulo está classificado como DIRECT: não há evidência de build.

## 4. Escolha da primeira fatia

Opções, ordenadas por risco:

- **A. Prova mínima sem código Blender.** Esqueleto Android (Gradle, NDK/CMake, JNI) com malha mínima própria e matemática de biblioteca externa. Desbloqueia NDK, JNI e viewport sem depender de DNA nem OpenImageIO.
- **B. Fatia de blenlib por cabeçalhos.** Compilar com NDK apenas templates e tipos de `BLI_*.hh` (vector, span, map, math types) num alvo próprio. Por verificar: se esses headers puxam tipos DNA, `fmt` ou TBB.
- **C. blenlib completo + DNA.** Exige compilar para Android `fmt`, `zlib`, `zstd`, OpenImageIO e, conforme as flags, TBB/GMP, e executar `makesdna` no host. Maior custo; só depois de A e B.

**Recomendação:** executar A de imediato (prova de viabilidade técnica da plataforma) e abrir B em paralelo como experimento em CI, para obter evidência real de compilação. C e BMesh só depois da auditoria de BKE.

## 5. Lacunas e próximos passos

- [ ] Ler CMake de `blenkernel`, `depsgraph`, `blentranslation`, `geometry`.
- [ ] Confirmar como `bf::dependencies::*` são resolvidos (pré-compilados vs. fonte) em `build_files/cmake`.
- [ ] Verificar `#ifdef` de `winstuff*.cc` e comportamento de blenlib sem TBB.
- [ ] Experimento B: lista mínima de headers e primeira compilação NDK.
- [ ] Validar layout DNA host→arm64.
