# NVIDIA OC

```
+--------------------------------------------------+
|                                                  |
|   .-""-.                            _            |
|  /  __  \                      ____/             |
|  | (  )  |                 ___/                  |
|  \  --  /             ___/                       |
|   '-..-'          __/                            |
|                __/                               |
|             __/                                  |
|          __/          ___________                |
|        _/          .-'           '-.             |
|      _/           /                 \            |
|     /            |                   |           |
|                  |                   |          |
|                   \                 /           |
|                    '-.           .-'            |
|                       '---------'               |
|                            |                     |
|                         (  O  )------\          |
|                                     \----\      |
|                                           '-->  |
|                                                  |
|                        O   /\   C               |
|                        O  /  \  C               |
|                                                  |
+--------------------------------------------------+
```

**NVIDIA OC 1.3.13** — aplicativo de overclock para GPUs NVIDIA, em C++17/Win32, para Windows 10/11 x64.

## O que é

O NVIDIA OC permite ajustar clocks, travas de clock, limite de potência e ventilação da placa de vídeo, além de monitorar clocks, temperaturas, consumo e offsets em tempo real — tudo numa janela só, sem depender de outro programa de overclock.

Ele foi feito para quem ajusta a própria GPU e quer que os valores fiquem como deixou: fechar o aplicativo não redefine nada na placa, e só o botão **Reset GPU** restaura os padrões. Os campos preenchidos podem ser guardados por GPU e reaparecem na próxima abertura, e a curva de ventilação continua ativa enquanto o aplicativo estiver aberto (pode estar minimizado na bandeja).

## Recursos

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

## Requisitos

- Windows 10/11 x64.
- Driver NVIDIA instalado.
- O executável solicita administrador ao abrir.

## Como usar

1. Extraia o pacote e abra `dist\NvidiaOC.exe`.
2. Selecione a GPU no seletor **Dispositivo NVIDIA** (use **Atualizar** se a placa não aparecer).
3. Preencha somente os parâmetros que deseja alterar. Campos vazios não modificam seu controle. Zero é válido nos offsets, mas não em locks ou potência.
4. Clique em **Apply** para validar e aplicar. Os comandos usam o UUID da GPU selecionada.
5. Acompanhe as leituras em **Leituras atuais** e o registro no rodapé da janela.

Para testar a interface sem uma GPU real, execute `dist\Demonstracao.bat`: nenhum ajuste é enviado a uma GPU real.

### Regras importantes

- **Memory Clock Offset:** o valor enviado ao driver é o digitado dividido por 2. Exemplo: digitado `2000`, enviado `1000`. Valores ímpares perdem a fração em direção a zero (`2001 → 1000`). O campo de entrada continua mostrando o valor digitado, e a leitura **Memory Offset efetivo** mostra o valor real consultado no driver.
- **Fechar não redefine a GPU:** encerrar pela janela, por ESC ou finalizando o processo não envia comandos de reset. Clocks, offsets, potência e o último percentual de fan aplicado permanecem no driver. Somente o botão **Reset GPU** solicita a restauração.
- **Não há reaplicação automática ao abrir:** o aplicativo não aplica overclock sozinho na inicialização. Aplique novamente se desejar.
- **A curva de fan exige o aplicativo aberto:** ao fechar, o acompanhamento da temperatura termina e permanece a última velocidade de fan solicitada. Para manter a curva dinâmica e a proteção térmica, deixe o aplicativo aberto (pode estar minimizado).
- **Aplique aos poucos e observe as temperaturas:** overclock aumenta consumo e temperatura. Se algo ficar instável, use **Reset GPU** para restaurar os padrões.

### Ventoinha simples

Preencha Init, Min e Max juntos, ou deixe os três vazios para não alterar o controle de ventoinhas. Deve valer `Min <= Init <= Max`.

- Init: percentual aplicado inicialmente.
- Até 40 °C: Min.
- De 40 a 80 °C: interpolação linear entre Min e Max.
- De 80 até menos de 85 °C: Max.
- A partir de 85 °C: solicita 100%, independentemente do máximo escolhido.

### Ventoinha avançada — cinco pontos

1. Clique em **Configuração avançada...**.
2. Em cada um dos cinco pontos, informe a temperatura alvo e o percentual da ventoinha. Dá para digitar nos campos ou girar os controles com o mouse; a roda do mouse e as setas ajustam uma unidade, Page Up/Page Down ajustam cinco, Home/End vão aos limites.
3. Clique em **OK** para confirmar a edição. Cancelar, ESC ou fechar essa janela descarta a edição feita nela.
4. Selecione **Avançado** no modo de fan e clique em **Apply** na janela principal.

As temperaturas devem crescer, sem repetição, entre 20 e 85 °C. Os percentuais ficam entre 0 e 100% e não podem diminuir nos pontos seguintes. A curva interpola linearmente os pontos vizinhos. Abaixo do primeiro ponto usa seu percentual; acima do último usa o percentual final. A proteção solicita 100% a partir de 85 °C.

Confirmar a janela da curva ou mudar o seletor não altera imediatamente o hardware. É necessário clicar em Apply. Até lá, uma curva aplicada anteriormente continua ativa.

### Botões

| Botão | O que faz |
|---|---|
| Apply | Valida e aplica os campos preenchidos. |
| Reset GPU | Zera os offsets tratados, libera locks, restaura o limite de potência padrão e devolve as ventoinhas ao modo automático. Não reinicia o hardware nem executa `nvidia-smi --gpu-reset`. |
| Clear Values | Limpa os campos principais sem desfazer o overclock aplicado. |
| Salvar | Exporta o preenchimento para JSON. |
| Carregar | Preenche os campos com um perfil, sem aplicar automaticamente. |
| Atualizar | Procura novamente os dispositivos. |

### Atalhos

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

### Perfis

- **Salvar** exporta o preenchimento para JSON; **Carregar** preenche os campos com um perfil, sem aplicar automaticamente. Revise os valores antes de Apply.
- Perfis da versão 1.0.0 continuam sendo aceitos. O novo formato é `schema_version: 2`.
- Um perfil associado a uma GPU ausente não é carregado em outra GPU silenciosamente. Para reutilizá-lo, edite `gpu_uuid` para vazio e escolha a placa desejada.

### Iniciar com o Windows

A opção **Iniciar com o Windows**, abaixo de "Manter valores dos campos ao fechar", registra o aplicativo para abrir junto com o sistema. O registro usa a chave por usuário `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, valor `NvidiaOC`, apontando para o executável atual.

A preferência é salva em `settings.json` (`start_with_windows`), independente da opção de manter valores, e o padrão é desligado. Na abertura, o registro do Windows é o que vale: se o programa foi movido de pasta, a entrada é corrigida para o executável atual; se a inicialização foi desativada no Gerenciador de Tarefas, a opção abre desmarcada e não é reativada sozinha.

## Configurações e arquivos

- Configuração: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\settings.json`.
- Registro: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\application.log`.
- No modo de demonstração, os arquivos são `demo-settings.json` e `demo.log`, separados do modo real.

A opção de manter valores guarda o preenchimento por GPU (identificado por UUID), incluindo campos vazios, zero e entradas incompletas. Os campos são salvos mesmo sem clicar em Apply. Quando a opção está desmarcada, os valores persistidos são removidos e a próxima abertura começa com os campos vazios.

## Compilação

Instale CMake e Visual Studio 2022 Build Tools com Desenvolvimento para desktop com C++ e Windows SDK, depois execute `build_windows.bat`:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

O build não remove configurações nem perfis. A execução dessa compilação pode exigir o Visual C++ Redistributable x64.

## Testes

```bat
ctest --test-dir build -C Release --output-on-failure
```

**107 verificações passam**, incluindo persistência por GPU, campos incompletos/vazios, desmarcar a preferência, conversão positiva/negativa de memória, migração de perfis, cinco pontos, interpolação, perda do sensor, restauração e a persistência da opção de iniciar com o Windows.

## Limitações conhecidas

- **Hotspot permanece N/D:** este backend não tem uma fonte documentada para esse sensor nas GeForce comuns. A leitura do núcleo não é usada como substituta. Demais leituras indisponíveis também mostram N/D.
- A aceitação de cada função depende do modelo da placa e do driver; offsets e ventoinhas usam a NVML oficial do driver, locks e limite de potência usam `nvidia-smi`.
- Reinicializações do Windows/driver ou outro programa podem alterar os ajustes; o aplicativo não grava configurações no firmware.

## Arquivos do projeto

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

## Referências

- [nvidia-smi](https://docs.nvidia.com/deploy/nvidia-smi/index.html)
- [NVML Device Commands](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceCommands.html)
- [NVML Device Queries](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceQueries.html)
- Headers incluídos: NVML 13.0.39 e nlohmann/json 3.11.3. Licenças e avisos em `THIRD_PARTY_NOTICES.txt`.

## Direitos

Copyright© Caio Fonseca — Todos os direitos reservados.
