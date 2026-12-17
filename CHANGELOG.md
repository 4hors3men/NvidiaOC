# CHANGELOG — NVIDIA OC 1.3.13

## Iniciar com o Windows

Nova opção **"Iniciar com o Windows"** na janela principal, logo abaixo de
"Manter valores dos campos ao fechar". Marcada, o aplicativo passa a abrir
junto com o Windows; desmarcada, o registro é removido.

- O registro usa a chave por usuário
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, valor `NvidiaOC`,
  apontando para o executável atual entre aspas.
- A preferência é salva em `settings.json` (`start_with_windows`),
  independente da opção de manter valores — como idioma e tema escuro — e o
  padrão é desligado. Configurações antigas sem a chave abrem desmarcadas.
- Na abertura, o registro do Windows é o que vale: se a entrada existir mas
  apontar para outra pasta (o programa foi movido), ela é corrigida para o
  executável atual; se o `settings.json` disser que está ligado mas não
  houver entrada no registro, ela é recriada; se a inicialização foi
  desativada no Gerenciador de Tarefas, a opção abre desmarcada e não é
  reativada sozinha.
- Marcar/desmarcar aplica na hora. Se o Windows recusar a alteração, a caixa
  volta ao estado anterior e mostra o erro.
- A opção aparece em inglês como "Start with Windows" e segue o tema escuro
  como os demais checkboxes. A janela principal ficou 15 px mais alta para
  acomodar a nova linha (log, status e botão de idioma desceram 15 px).

### Arquivos alterados

- `src/main.cpp` — funções de leitura/escrita da chave Run e do
  `StartupApproved`, sincronização na abertura, tratamento do clique no
  checkbox, inclusão da opção em `savePreferences()`/`setBusy()` e na
  tradução dos controles; versão 1.3.12 → 1.3.13.
- `src/settings.hpp` — campo `startWithWindows` e chave JSON
  `start_with_windows`, lida antes do retorno de compatibilidade para
  continuar valendo mesmo com "manter valores" desmarcado.
- `src/resource.h` — `ID_STARTUP` (520).
- `src/app.rc` — checkbox "Iniciar com o Windows", nova altura do diálogo
  e reposicionamento da nota, do log, do status e do botão de idioma;
  versão 1.3.12 → 1.3.13.
- `src/i18n.hpp` — tradução da opção, das mensagens de ativação/desativação
  e dos erros de registro.
- `src/app.manifest` — versão 1.3.5.0 → 1.3.13.0.
- `CMakeLists.txt`, `build_windows.bat`, `build_release.ps1` — versão
  1.3.12 → 1.3.13.
- `tests/core_tests.cpp` — 5 novas verificações: persistência com "manter
  valores" desmarcado, padrão desligado, compatibilidade com configurações
  antigas sem a chave e tradução para o inglês.
- `LEIA-ME.md` — documentação da nova opção e contagem de verificações
  102 → 107.

### Validação

- `tests/core_tests.cpp`: **107 verificações passaram** (eram 102).
- `src/main.cpp` compilado e linkado com o compilador cruzado MinGW
  (`x86_64-w64-mingw32-g++`, C++17, mesmos defines do projeto) e `app.rc`
  compilado com `windres`, sem erros (só o aviso pré-existente de
  `NOMINMAX` redefinido, que vem dos defines da linha de comando).
- Não foi possível rodar o executável x64 sob Wine neste ambiente (falta o
  `wine32`), então a conferência visual e o teste de reiniciar o Windows
  ainda precisam ser feitos no Windows real: marcar a opção, reiniciar e
  conferir se o aplicativo abre; desmarcar, reiniciar e conferir se não
  abre. Também vale conferir a entrada no Gerenciador de Tarefas → guia
  Inicializar.
