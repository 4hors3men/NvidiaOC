# NVIDIA OC

<img src="src/logo-final.png" alt="NVIDIA OC logo" width="128">

**NVIDIA OC 1.3.13** — an overclocking application for NVIDIA GPUs, written in C++17/Win32 for Windows 10/11 x64.

> **Language / Idioma:** [English](#english) · [Português](#português)

---

## English

### What it is

NVIDIA OC lets you adjust clocks, clock locks, power limit, and fan control on your graphics card, and monitor clocks, temperatures, power draw, and offsets in real time — all in a single window, without relying on another overclocking program.

It is built for people who tune their own GPU and want the settings to stay as they left them: closing the application does not reset anything on the card, and only the **Reset GPU** button restores the defaults. The field values can be saved per GPU and restored the next time you open the app, and the fan curve keeps running while the application is open (it can sit minimized in the tray).

### Features

- **Overclocking:** Core Clock Offset, Lock Core Clock, Memory Clock Offset, Lock Memory Clock, and Power Limit, applied per GPU (identified by UUID).
- **Monitoring:** core and memory clocks, GPU and VRAM temperatures, fan speed, power draw and power limit, current offsets.
- **Simple fan:** Init, Min, and Max, with thermal protection (100% from 85 °C).
- **Advanced fan:** five-point curve (temperature × percentage), with its own window and preview chart.
- **V/F curve:** voltage/frequency curve editor (add-on `vf_curve.dll`).
- **Profiles:** save and load settings as JSON, per GPU.
- **Remember field values on exit:** the field values, selected GPU, fan mode, and curve are saved per GPU and restored when the app opens.
- **Language:** Brazilian Portuguese and English, switchable instantly with the flag button (Alt+I); the choice is saved.
- **Dark theme:** persistent (Ctrl+T).
- **Start with Windows:** option to launch the application when the system starts.
- **Tray:** minimizing or pressing ESC sends the app to the tray; clicking the icon restores it, right-clicking offers Open/Exit. The X closes the application.
- **Multiple GPUs:** discovery combines `nvidia-smi` and NVML by UUID.

### Requirements

- Windows 10/11 x64.
- NVIDIA driver installed.
- The executable requests administrator privileges when it opens.

### How to use

1. Extract the package and open `dist\NvidiaOC.exe`.
2. Select the GPU in the **NVIDIA device** dropdown (use **Refresh** if the card does not show up).
3. Fill in only the parameters you want to change. Empty fields do not change their control. Zero is valid for offsets, but not for locks or power limit.
4. Click **Apply** to validate and apply. Commands use the UUID of the selected GPU.
5. Watch the readings under **Current readings** and the log at the bottom of the window.

To try the interface without a real GPU, run `dist\Demonstracao.bat`: no settings are sent to a real GPU.

#### Important rules

- **Memory Clock Offset:** the value sent to the driver is the entered value divided by 2. Example: entered `2000`, sent `1000`. Odd values lose the fraction toward zero (`2001 → 1000`). The input field keeps showing the entered value, and the **Effective Memory Offset** reading shows the actual value queried from the driver.
- **Closing does not reset the GPU:** closing the window, pressing ESC, or killing the process sends no reset commands. Clocks, offsets, power limit, and the last applied fan percentage stay on the driver. Only the **Reset GPU** button requests a restore.
- **No automatic re-apply on open:** the application does not apply overclock settings by itself at startup. Apply them again if you want them.
- **The fan curve needs the application running:** when you close it, temperature tracking stops and the last requested fan speed remains. To keep the dynamic curve and thermal protection, leave the application open (it can be minimized).
- **Apply gradually and watch the temperatures:** overclocking increases power draw and temperature. If anything becomes unstable, use **Reset GPU** to restore the defaults.

#### Simple fan

Fill in Init, Min, and Max together, or leave all three empty to leave fan control unchanged. `Min <= Init <= Max` must hold.

- Init: percentage applied initially.
- Up to 40 °C: Min.
- From 40 to 80 °C: linear interpolation between Min and Max.
- From 80 to just under 85 °C: Max.
- From 85 °C: requests 100%, regardless of the chosen maximum.

#### Advanced fan — five points

1. Click **Advanced settings...**.
2. For each of the five points, enter the target temperature and the fan percentage. You can type in the fields or turn the knobs with the mouse; the mouse wheel and arrow keys adjust one unit, Page Up/Page Down adjust five, Home/End jump to the limits.
3. Click **OK** to confirm the edit. Cancel, ESC, or closing that window discards the edits made in it.
4. Select **Advanced** in the fan mode dropdown and click **Apply** in the main window.

Temperatures must increase, with no duplicates, between 20 and 85 °C. Percentages stay between 0 and 100% and must not decrease across the following points. The curve interpolates linearly between neighboring points. Below the first point it uses that point's percentage; above the last point it uses the final percentage. Protection requests 100% from 85 °C.

Confirming the curve window or changing the dropdown does not change the hardware immediately. You need to click Apply. Until then, a previously applied curve stays active.

#### Buttons

| Button | What it does |
|---|---|
| Apply | Validates and applies the filled-in fields. |
| Reset GPU | Zeroes the handled offsets, releases locks, restores the default power limit, and returns the fans to automatic mode. It does not restart the hardware or run `nvidia-smi --gpu-reset`. |
| Clear Values | Clears the main fields without undoing the applied overclock. |
| Save | Exports the field values to JSON. |
| Load | Fills the fields from a profile, without applying automatically. |
| Refresh | Searches for the devices again. |

#### Shortcuts

| Shortcut | Action |
|---|---|
| F1 | About |
| Alt+U | Refresh |
| Alt+A | Apply |
| Alt+R | Reset GPU |
| Alt+L | Clear Values |
| Alt+S | Save |
| Alt+O | Load |
| Alt+F | Advanced settings |
| Alt+V | V/F Curve (add-on) |
| Alt+I | Language |
| Ctrl+T | Dark theme |
| ESC | Minimize to tray |

#### Profiles

- **Save** exports the field values to JSON; **Load** fills the fields from a profile, without applying automatically. Review the values before clicking Apply.
- Profiles from version 1.0.0 are still accepted. The new format is `schema_version: 2`.
- A profile tied to a missing GPU is not silently loaded onto another GPU. To reuse it, edit `gpu_uuid` to empty and select the desired card.

#### Start with Windows

The **Start with Windows** option, below "Remember field values on exit", registers the application to launch when the system starts. It uses the per-user key `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value `NvidiaOC`, pointing to the current executable.

The preference is saved in `settings.json` (`start_with_windows`), independently of the remember-values option, and defaults to off. At startup, the Windows registry is what counts: if the program was moved to another folder, the entry is corrected to the current executable; if startup was disabled in Task Manager, the option opens unchecked and is not re-enabled by itself.

#### Settings and files

- Settings: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\settings.json`.
- Log: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\application.log`.
- In demo mode, the files are `demo-settings.json` and `demo.log`, kept separate from real mode.

The remember-values option saves the field values per GPU (identified by UUID), including empty fields, zero, and unfinished entries. The fields are saved even without clicking Apply. When the option is unchecked, the saved values are removed and the next launch starts with empty fields.

#### Building

Install CMake and Visual Studio 2022 Build Tools with Desktop development with C++ and the Windows SDK, then run `build_windows.bat`:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The build does not remove settings or profiles. Running this build may require the Visual C++ Redistributable x64.

#### Tests

```bat
ctest --test-dir build -C Release --output-on-failure
```

**107 checks pass**, including per-GPU persistence, incomplete/empty fields, unchecking the preference, positive/negative memory conversion, profile migration, five points, interpolation, sensor loss, restore, and persistence of the Start with Windows option.

#### Known limitations

- **Hotspot stays N/A:** this backend has no documented source for that sensor on common GeForce cards. The core reading is not used as a substitute. Other unavailable readings also show N/A.
- Whether each function is accepted depends on the card model and driver; offsets and fans use the driver's official NVML, locks and power limit use `nvidia-smi`.
- Windows/driver restarts or another program may change the settings; the application does not write settings to the firmware.

#### Project files

| File | Responsibility |
|---|---|
| `src/main.cpp` | Main window, worker, selection, loading, and saving. |
| `src/settings.hpp` | Persistence of language, per-GPU drafts, and migration of old settings. |
| `src/i18n.hpp` | PT-BR/English catalog and message translation. |
| `src/language_ui.hpp` | Translation of controls and drawing of the flags. |
| `src/fan_dialog.hpp` | Advanced window, rotary knobs, chart, and edit sizing. |
| `src/model.hpp` | Validation, profiles, memory conversion, and curve interpolation. |
| `src/engine.hpp` | Applying, restoring, and tracking the curves. |
| `src/windows_backend.hpp` | nvidia-smi, NVML, and the demo backend. |
| `tests/core_tests.cpp` | Tests with a simulated backend and injected failures. |

#### References

- [nvidia-smi](https://docs.nvidia.com/deploy/nvidia-smi/index.html)
- [NVML Device Commands](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceCommands.html)
- [NVML Device Queries](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceQueries.html)
- Included headers: NVML 13.0.39 and nlohmann/json 3.11.3. Licenses and notices in `THIRD_PARTY_NOTICES.txt`.

#### Rights

Copyright© Caio Fonseca — All rights reserved.

---

<p align="center"><strong>⬇&nbsp;&nbsp;🇧🇷&nbsp;&nbsp;VERSÃO EM PORTUGUÊS ABAIXO&nbsp;&nbsp;🇧🇷&nbsp;&nbsp;⬇</strong></p>

---

## Português

### O que é

O NVIDIA OC permite ajustar clocks, travas de clock, limite de potência e ventilação da placa de vídeo, além de monitorar clocks, temperaturas, consumo e offsets em tempo real — tudo numa janela só, sem depender de outro programa de overclock.

Ele foi feito para quem ajusta a própria GPU e quer que os valores fiquem como deixou: fechar o aplicativo não redefine nada na placa, e só o botão **Reset GPU** restaura os padrões. Os campos preenchidos podem ser guardados por GPU e reaparecem na próxima abertura, e a curva de ventilação continua ativa enquanto o aplicativo estiver aberto (pode estar minimizado na bandeja).

### Recursos

- **Overclock:** Core Clock Offset, Lock Core Clock, Memory Clock Offset, Lock Memory Clock e Power Limit, aplicados por GPU (identificada por UUID).
- **Monitoramento:** clocks do núcleo e da memória, temperatura da GPU e da VRAM, velocidade da ventoinha, consumo e limite de potência, offsets atuais.
- **Ventoinha simples:** Init, Min e Max, com proteção térmica (100% a partir de 85 °C).
- **Ventoinha avançada:** curva de cinco pontos (temperatura × percentual), com janela própria e gráfico de prévia.
- **Curva V/F:** editor de curva tensão/frequência (add-on `vf_curve.dll`).
- **Perfis:** salvar e carregar ajustes em JSON, por GPU.
- **Manter valores dos campos ao fechar:** o preenchimento, a GPU selecionada, o modo de fan e a curva são guardados por GPU e restaurados ao abrir.
- **Idioma:** Português-BR e inglês, com troca imediata pelo botão de bandeira (Alt+I); a escolha é salva.
- **Tema escuro:** persistente (Ctrl+T).
- **Iniciar com o Windows:** opção para abrir o aplicativo junto com o sistema.
- **Bandeja:** minimizar ou pressionar ESC envia para a bandeja; clique no ícone restaura, botão direito oferece Abrir/Sair. O X encerra a aplicação.
- **Várias GPUs:** descoberta combina `nvidia-smi` e NVML por UUID.

### Requisitos

- Windows 10/11 x64.
- Driver NVIDIA instalado.
- O executável solicita administrador ao abrir.

### Como usar

1. Extraia o pacote e abra `dist\NvidiaOC.exe`.
2. Selecione a GPU no seletor **Dispositivo NVIDIA** (use **Atualizar** se a placa não aparecer).
3. Preencha somente os parâmetros que deseja alterar. Campos vazios não modificam seu controle. Zero é válido nos offsets, mas não em locks ou potência.
4. Clique em **Apply** para validar e aplicar. Os comandos usam o UUID da GPU selecionada.
5. Acompanhe as leituras em **Leituras atuais** e o registro no rodapé da janela.

Para testar a interface sem uma GPU real, execute `dist\Demonstracao.bat`: nenhum ajuste é enviado a uma GPU real.

#### Regras importantes

- **Memory Clock Offset:** o valor enviado ao driver é o digitado dividido por 2. Exemplo: digitado `2000`, enviado `1000`. Valores ímpares perdem a fração em direção a zero (`2001 → 1000`). O campo de entrada continua mostrando o valor digitado, e a leitura **Memory Offset efetivo** mostra o valor real consultado no driver.
- **Fechar não redefine a GPU:** encerrar pela janela, por ESC ou finalizando o processo não envia comandos de reset. Clocks, offsets, potência e o último percentual de fan aplicado permanecem no driver. Somente o botão **Reset GPU** solicita a restauração.
- **Não há reaplicação automática ao abrir:** o aplicativo não aplica overclock sozinho na inicialização. Aplique novamente se desejar.
- **A curva de fan exige o aplicativo aberto:** ao fechar, o acompanhamento da temperatura termina e permanece a última velocidade de fan solicitada. Para manter a curva dinâmica e a proteção térmica, deixe o aplicativo aberto (pode estar minimizado).
- **Aplique aos poucos e observe as temperaturas:** overclock aumenta consumo e temperatura. Se algo ficar instável, use **Reset GPU** para restaurar os padrões.

#### Ventoinha simples

Preencha Init, Min e Max juntos, ou deixe os três vazios para não alterar o controle de ventoinhas. Deve valer `Min <= Init <= Max`.

- Init: percentual aplicado inicialmente.
- Até 40 °C: Min.
- De 40 a 80 °C: interpolação linear entre Min e Max.
- De 80 até menos de 85 °C: Max.
- A partir de 85 °C: solicita 100%, independentemente do máximo escolhido.

#### Ventoinha avançada — cinco pontos

1. Clique em **Configuração avançada...**.
2. Em cada um dos cinco pontos, informe a temperatura alvo e o percentual da ventoinha. Dá para digitar nos campos ou girar os controles com o mouse; a roda do mouse e as setas ajustam uma unidade, Page Up/Page Down ajustam cinco, Home/End vão aos limites.
3. Clique em **OK** para confirmar a edição. Cancelar, ESC ou fechar essa janela descarta a edição feita nela.
4. Selecione **Avançado** no modo de fan e clique em **Apply** na janela principal.

As temperaturas devem crescer, sem repetição, entre 20 e 85 °C. Os percentuais ficam entre 0 e 100% e não podem diminuir nos pontos seguintes. A curva interpola linearmente os pontos vizinhos. Abaixo do primeiro ponto usa seu percentual; acima do último usa o percentual final. A proteção solicita 100% a partir de 85 °C.

Confirmar a janela da curva ou mudar o seletor não altera imediatamente o hardware. É necessário clicar em Apply. Até lá, uma curva aplicada anteriormente continua ativa.

#### Botões

| Botão | O que faz |
|---|---|
| Apply | Valida e aplica os campos preenchidos. |
| Reset GPU | Zera os offsets tratados, libera locks, restaura o limite de potência padrão e devolve as ventoinhas ao modo automático. Não reinicia o hardware nem executa `nvidia-smi --gpu-reset`. |
| Clear Values | Limpa os campos principais sem desfazer o overclock aplicado. |
| Salvar | Exporta o preenchimento para JSON. |
| Carregar | Preenche os campos com um perfil, sem aplicar automaticamente. |
| Atualizar | Procura novamente os dispositivos. |

#### Atalhos

| Atalho | Ação |
|---|---|
| F1 | Sobre |
| Alt+U | Atualizar |
| Alt+A | Aplicar |
| Alt+R | Redefinir GPU |
| Alt+L | Limpar valores |
| Alt+S | Salvar |
| Alt+O | Carregar |
| Alt+F | Configuração avançada |
| Alt+V | Curva V/F (add-on) |
| Alt+I | Idioma |
| Ctrl+T | Tema escuro |
| ESC | Minimizar para a bandeja |

#### Perfis

- **Salvar** exporta o preenchimento para JSON; **Carregar** preenche os campos com um perfil, sem aplicar automaticamente. Revise os valores antes de Apply.
- Perfis da versão 1.0.0 continuam sendo aceitos. O novo formato é `schema_version: 2`.
- Um perfil associado a uma GPU ausente não é carregado em outra GPU silenciosamente. Para reutilizá-lo, edite `gpu_uuid` para vazio e escolha a placa desejada.

#### Iniciar com o Windows

A opção **Iniciar com o Windows**, abaixo de "Manter valores dos campos ao fechar", registra o aplicativo para abrir junto com o sistema. O registro usa a chave por usuário `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, valor `NvidiaOC`, apontando para o executável atual.

A preferência é salva em `settings.json` (`start_with_windows`), independente da opção de manter valores, e o padrão é desligado. Na abertura, o registro do Windows é o que vale: se o programa foi movido de pasta, a entrada é corrigida para o executável atual; se a inicialização foi desativada no Gerenciador de Tarefas, a opção abre desmarcada e não é reativada sozinha.

#### Configurações e arquivos

- Configuração: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\settings.json`.
- Registro: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\application.log`.
- No modo de demonstração, os arquivos são `demo-settings.json` e `demo.log`, separados do modo real.

A opção de manter valores guarda o preenchimento por GPU (identificado por UUID), incluindo campos vazios, zero e entradas incompletas. Os campos são salvos mesmo sem clicar em Apply. Quando a opção está desmarcada, os valores persistidos são removidos e a próxima abertura começa com os campos vazios.

#### Compilação

Instale CMake e Visual Studio 2022 Build Tools com Desenvolvimento para desktop com C++ e Windows SDK, depois execute `build_windows.bat`:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

O build não remove configurações nem perfis. A execução dessa compilação pode exigir o Visual C++ Redistributable x64.

#### Testes

```bat
ctest --test-dir build -C Release --output-on-failure
```

**107 verificações passam**, incluindo persistência por GPU, campos incompletos/vazios, desmarcar a preferência, conversão positiva/negativa de memória, migração de perfis, cinco pontos, interpolação, perda do sensor, restauração e a persistência da opção de iniciar com o Windows.

#### Limitações conhecidas

- **Hotspot permanece N/D:** este backend não tem uma fonte documentada para esse sensor nas GeForce comuns. A leitura do núcleo não é usada como substituta. Demais leituras indisponíveis também mostram N/D.
- A aceitação de cada função depende do modelo da placa e do driver; offsets e ventoinhas usam a NVML oficial do driver, locks e limite de potência usam `nvidia-smi`.
- Reinicializações do Windows/driver ou outro programa podem alterar os ajustes; o aplicativo não grava configurações no firmware.

#### Arquivos do projeto

| Arquivo | Responsabilidade |
|---|---|
| `src/main.cpp` | Janela principal, worker, seleção, carregamento e salvamento. |
| `src/settings.hpp` | Persistência do idioma, dos rascunhos por GPU e migração da configuração antiga. |
| `src/i18n.hpp` | Catálogo PT-BR/inglês e tradução das mensagens. |
| `src/language_ui.hpp` | Tradução dos controles e desenho das bandeiras. |
| `src/fan_dialog.hpp` | Janela avançada, controles giratórios, gráfico e dimensionamento dos edits. |
| `src/model.hpp` | Validação, perfis, conversão de memória e interpolação das curvas. |
| `src/engine.hpp` | Aplicação, restauração e acompanhamento das curvas. |
| `src/windows_backend.hpp` | nvidia-smi, NVML e backend de demonstração. |
| `tests/core_tests.cpp` | Testes com backend simulado e falhas injetadas. |

#### Referências

- [nvidia-smi](https://docs.nvidia.com/deploy/nvidia-smi/index.html)
- [NVML Device Commands](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceCommands.html)
- [NVML Device Queries](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceQueries.html)
- Headers incluídos: NVML 13.0.39 e nlohmann/json 3.11.3. Licenças e avisos em `THIRD_PARTY_NOTICES.txt`.

#### Direitos

Copyright© Caio Fonseca — Todos os direitos reservados.
