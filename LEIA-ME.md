# Versão 1.3.13

## Iniciar com o Windows — 1.3.13
Nova opção **"Iniciar com o Windows"** na janela principal, logo abaixo de "Manter valores dos campos ao fechar". Marcada, o aplicativo é registrado para abrir junto com o Windows; desmarcada, o registro é removido. A opção funciona em português e em inglês ("Start with Windows") e segue o tema escuro como os demais checkboxes.

O registro usa a chave por usuário `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, valor `NvidiaOC`, apontando para o executável atual entre aspas. A preferência é salva em `settings.json` (`start_with_windows`) independente da opção de manter valores — como idioma e tema escuro — e o padrão é desligado; configurações antigas sem a chave abrem com a opção desmarcada.

Na abertura, o registro do Windows é o que vale: se a entrada existir mas apontar para outra pasta (o programa foi movido), ela é corrigida para o executável atual; se o `settings.json` disser que está ligado mas não houver entrada no registro, ela é recriada; se a inicialização foi desativada no Gerenciador de Tarefas, a opção abre desmarcada e não é reativada sozinha. Marcar/desmarcar aplica na hora; se o Windows recusar a alteração, a caixa volta ao estado anterior e mostra o erro. Como a curva de fan só continua ativa com o processo aberto, ligar essa opção mantém o controle da ventoinha após reiniciar o computador.

Validação no Windows ainda necessária: marcar a opção, reiniciar e conferir se o aplicativo abre; desmarcar, reiniciar e conferir se não abre.

Correção de pintura na versão 1.3.5: caixas de grupo excluem a área dos controles irmãos da sua pintura e não executam o apagamento nativo no tema escuro. Isso impede que uma repintura posterior do grupo apague rótulos já desenhados, independentemente da ordem de pintura.

## Correção de identificação e contraste — 1.3.5
Caption do recurso principal corrigido de 1.3.2 para 1.3.5. Textos estáticos passam a ser pintados explicitamente com a paleta escura; ícones e gráfico mantêm seus desenhos próprios. Paleta e repintura reaplicadas ao restaurar, reativar e receber alterações de vídeo/tema do Windows. Validação em mineração prolongada requer o computador de destino.

## Descoberta de múltiplas GPUs — versão 1.3.5
Descoberta combina nvidia-smi e NVML por UUID mesmo quando nvidia-smi retorna uma lista parcial. A ausência do nome não exclui uma GPU acessível pela NVML. GPUs inacessíveis ao driver NVML não podem ser controladas por este backend.

## Correções — versão mantida em 1.3.5
ESC interceptado antes do controle de log e da navegação de diálogo para minimizar à bandeja. Janelas secundárias preservam ESC para fechar. Repintura imediata dos checkboxes ao traduzir os textos e alterar o estado de navegação por teclado.

## Fundo do ícone — 1.3.5
Fundo do ícone e do logo ajustado para RGB(60,60,60), preservando a geometria aprovada.

## Arte final aprovada — versão 1.3.5
Ponteiro construído geometricamente: centro e ponto médio da base em (640,870), direção de 18 graus acima da horizontal, equivalente a 90% da escala semicircular. Gauge e OC rebaixados; gráfico mais inclinado. Logo Sobre 64×64.

## Revisão visual — versão mantida em 1.3.5
Ponteiro com origem visível no centro do eixo, gauge e OC mais baixos e gráfico mais inclinado.

## Versão 1.3.5
Ícone corrigido: símbolo NVIDIA, OC menor com raio e ponteiro próximo de 85% da escala semicircular. Fundo limpo. Logo Sobre continua em 64×64.

## Versão 1.3.5
Ícone simplificado e paleta reduzida para 16 cores; logo do Sobre em 64×64 pixels.

## Versão 1.3.5
Sobre reorganizado: logo de 48 pixels central no topo, título em negrito, versão abaixo e botão OK centralizado. Atalho Sobre: F1.

# Versão 1.3.5
Ícone atualizado. Sobre compactado. Checkbox alinhado pelo fim do texto à borda direita dos botões Atualizar/Carregar.
Atalhos: F1 Sobre; Alt+U Atualizar; Alt+A Aplicar; Alt+R Redefinir GPU; Alt+L Limpar; Alt+S Salvar; Alt+O Carregar; Alt+F Configuração avançada; Alt+I Idioma. Ctrl+T mantém Tema escuro. Hints atualizados.

## Versão 1.3.5
Minimizar ou pressionar ESC na janela principal envia para a bandeja. Clique no ícone para restaurar; botão direito oferece Abrir/Sair. O X encerra a aplicação. O monitoramento e as curvas continuam ativos enquanto minimizada.
Tema escuro com cores baseadas no print UPX GUI, texto de checkboxes/grupos e combos corrigidos. Checkbox reposicionado à direita na linha da configuração avançada. Hints dos botões mostram seus atalhos.

# Novidades 1.3.5
Tema escuro persistente e ícone na janela Sobre.

Atalhos: F1 Sobre; Alt+U Atualizar; Alt+A Aplicar; Alt+R Redefinir GPU; Alt+L Limpar valores; Alt+S Salvar; Alt+O Carregar; Alt+F Configuração avançada; Ctrl+T Tema escuro; Alt+I Idioma. Na janela avançada: Enter confirma; Esc cancela.

# NVIDIA OC 1.3.13

Aplicação C++17/Win32 para Windows 10/11 x64. Extraia o pacote e abra `dist\NvidiaOC.exe`. O driver NVIDIA deve estar instalado; o executável solicita administrador. Para testar a interface com dados simulados, execute `dist\Demonstracao.bat`.

## Ajustes da versão 1.3.5

- Atualizar e Configuração avançada foram ampliados verticalmente em um pixel lógico acima e abaixo dos respectivos combos, compensando a margem interna da borda dos botões nativos.
- O ajuste acompanha a escala da tela e busca alinhar o contorno visível dos botões ao topo e à base dos combos, conforme as linhas-guia do print.
- Compilação verificada; conferência visual no Windows ainda necessária.

## Recursos da versão 1.2.0

- **Português-BR / inglês:** botão de bandeira no canto inferior direito. A bandeira britânica muda para inglês; a brasileira volta para Português-BR. A troca é imediata na janela principal, configuração avançada, Sobre, validações, leituras e mensagens do aplicativo.
- **Idioma persistente:** a escolha é salva mesmo com “Manter valores dos campos ao fechar” desmarcado. Configurações anteriores abrem em Português-BR. Trocar idioma não aplica ajustes nem redefine a GPU, não troca a GPU selecionada e não altera campos, unidades, modo de fan ou pontos da curva.
- **Atualizar:** largura reduzida para a mesma de Sobre. Ambos ocupam a mesma coluna; Atualizar fica centralizado na altura real do combo de dispositivos, considerando a escala da janela.
- **Bandeiras nativas:** desenhadas com GDI, sem depender do suporte do Windows a emojis. O botão tem foco por Tab, ativação por Espaço e descrição do idioma de destino.

Os botões **Apply / Reset GPU / Clear Values** aparecem como **Aplicar / Redefinir GPU / Limpar valores** em Português-BR. No restante deste guia, os nomes originais em inglês também identificam esses comandos. As chaves dos perfis JSON continuam inalteradas. Mensagens técnicas fornecidas pelo driver e pelo parser JSON podem manter o idioma original; os controles do seletor de arquivos do Windows seguem o idioma do sistema. O histórico visível é traduzido ao alternar; o arquivo de log mantém as mensagens originais para diagnóstico.

### Conferência da interface no Windows

1. Abra `dist\Demonstracao.bat`: nenhum ajuste é enviado a uma GPU real.
2. Clique na bandeira britânica e confira os botões, leituras, mensagens e a janela **Advanced settings...**. Clique na bandeira brasileira para retornar.
3. Digite `2000` no offset de memória, mude o modo de fan e edite a curva; alterne idiomas e confira a preservação dos valores e da GPU selecionada.
4. Desmarque a opção de manter valores, escolha inglês e reinicie: o idioma permanece inglês, mas os campos abrem vazios.
5. Confira Atualizar/Refresh na mesma coluna de Sobre/About e no centro da altura do combo, especialmente nas escalas de tela que você utiliza.

## Recursos mantidos das versões anteriores

- **Manter valores dos campos ao fechar:** agora salva o preenchimento, a GPU selecionada, o modo de fan e os cinco pontos avançados. Os dados reaparecem ao abrir o aplicativo. Cada GPU tem seus próprios valores, identificados por UUID. Os campos são salvos mesmo sem clicar em Apply, incluindo campos vazios, zero e entradas incompletas. A validação ocorre ao aplicar ou exportar um perfil.
- **Fechamento corrigido:** encerrar pela janela, ESC ou finalização do processo não envia comandos de reset. Clocks, offsets, potência e o último percentual de fan aplicado permanecem no driver. Somente o botão Reset GPU solicita a restauração. A opção de manter valores continua relacionada apenas ao preenchimento dos campos. Não há reaplicação automática de OC ao abrir.
- **Edits compactos:** altura calculada pelo tamanho real da fonte, com pequena margem; texto centralizado horizontalmente. O espaço vertical foi reduzido para acompanhar a altura da linha de texto.
- **Memory Clock Offset:** o campo e o arquivo mantêm o valor digitado, mas o valor enviado ao driver é dividido por dois. Exemplo: digitado `2000`, enviado `1000`. A conversão é feita uma única vez, antes da validação dos limites da placa. Valores negativos também são divididos por dois. Como a NVML recebe MHz inteiros, valores ímpares perdem a fração em direção a zero: `2001 → 1000`, `-2001 → -1000`.
- **Salvar / Carregar:** nomes dos botões abreviados. O formato dos perfis continua sendo JSON.
- **Fan simples ou avançado:** escolha no seletor “Modo de fan”. A configuração avançada tem janela exclusiva, cinco pontos, dez controles giratórios (temperatura e percentual de cada ponto), campos para digitação e gráfico de prévia.

O campo de leitura **Memory Offset efetivo** mostra o valor real consultado no driver — por exemplo, 1000 — enquanto o campo de entrada continua mostrando 2000. Lock Memory Clock não recebe essa divisão.

## Manter o preenchimento

1. Marque **Manter valores dos campos ao fechar**.
2. Preencha os valores e configure o modo de fan desejado. Não é necessário aplicar o overclock para salvar o preenchimento.
3. Feche e abra novamente o aplicativo.

Quando a opção está desmarcada, os valores persistidos são removidos; a próxima abertura começa com os campos vazios e o modo simples. Durante uma mesma execução, ainda é possível alternar entre GPUs e recuperar seus rascunhos. Clear Values limpa os oito campos da janela principal, sem alterar a GPU nem apagar a curva avançada.

A configuração fica em `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\settings.json`. O modo de demonstração usa `demo-settings.json`, separado do modo real. O programa migra a preferência da versão 1.0.0, mas aquela versão não gravava os valores dos campos; não há como recuperar um preenchimento que ela não salvou.

## Fan simples

Preencha Init, Min e Max juntos, ou deixe os três vazios para não alterar o controle de ventoinhas. Deve valer `Min <= Init <= Max`.

- Init: percentual aplicado inicialmente.
- Até 40 °C: Min.
- De 40 a 80 °C: interpolação linear entre Min e Max.
- De 80 até menos de 85 °C: Max.
- A partir de 85 °C: solicita 100%, independentemente do máximo escolhido.

## Fan avançado — cinco pontos

1. Clique em **Configuração avançada...**.
2. Em cada um dos cinco pontos, informe a temperatura alvo e o percentual da ventoinha.
3. Digite nos campos ou arraste o indicador circular ao redor do botão. A roda do mouse e as setas ajustam uma unidade; Page Up/Page Down ajustam cinco; Home/End vão aos limites do controle.
4. Clique em **OK** para confirmar a edição. Cancelar, ESC ou fechar essa janela descarta a edição feita nela.
5. Selecione **Avançado** no modo de fan e clique em **Apply** na janela principal.

As temperaturas devem crescer, sem repetição, entre 20 e 85 °C. Os percentuais ficam entre 0 e 100% e não podem diminuir nos pontos seguintes. A faixa que a placa aceita também é verificada ao aplicar. Os cinco pontos iniciais são apenas um modelo editável; abrir a janela não os aplica ao hardware.

A curva interpola linearmente os pontos vizinhos. Abaixo do primeiro ponto usa seu percentual; acima do último usa o percentual final. A proteção já existente solicita 100% a partir de 85 °C. Ao aplicar o modo avançado, o percentual inicial é calculado pela temperatura atual da GPU; Init/Min/Max do modo simples não governam esse modo.

Os campos simples ficam desabilitados no modo avançado, e sua edição é preservada ao alternar o modo durante a sessão. Os cinco pontos também permanecem guardados ao voltar ao modo simples. O modo de fan e a curva são incluídos nos perfis exportados e, quando habilitada a opção de manter valores, nas configurações de abertura.

Confirmar a janela da curva ou mudar o seletor não altera imediatamente o hardware. É necessário clicar em Apply. Até lá, uma curva aplicada anteriormente continua ativa.

## Overclock e monitoramento

Selecione a GPU e preencha somente os parâmetros desejados. Core Clock Offset e os locks usam MHz; Power Limit usa watts. Memory Clock Offset usa a conversão descrita acima. Campos vazios não modificam seu controle. Zero é válido nos offsets, mas não em locks ou potência.

- **Apply:** valida e aplica os campos preenchidos. Os comandos usam o UUID da GPU selecionada.
- **Reset GPU:** zera os offsets tratados, libera locks, restaura o limite de potência padrão e devolve as ventoinhas ao modo automático. Não reinicia o hardware nem executa `nvidia-smi --gpu-reset`.
- **Clear Values:** limpa os campos principais sem desfazer o overclock aplicado.
- **Salvar:** exporta o preenchimento para JSON.
- **Carregar:** preenche os campos com um perfil, sem aplicar automaticamente.
- **Atualizar:** procura novamente os dispositivos.

Perfis da versão 1.0.0 continuam sendo aceitos. O valor de memória contido neles é mantido como valor de entrada e passa a seguir a regra `/ 2` desta versão. Revise os valores antes de Apply. O novo formato é `schema_version: 2`. Um perfil associado a uma GPU ausente não é carregado em outra GPU silenciosamente. Para reutilizá-lo, edite `gpu_uuid` para vazio e escolha a placa desejada.

Locks e limite de potência usam nvidia-smi; offsets e ventoinhas usam a NVML oficial do driver. A divisão de Memory Clock Offset ocorre antes de chamar a NVML. Os offsets usam P0 na API moderna, com fallback às funções legadas. A aceitação de cada função depende do modelo e do driver.

As leituras exibem clocks, temperatura da GPU, temperatura da VRAM quando disponível, velocidade agregada/primeira ventoinha, consumo, limite de potência e offsets. **Hotspot permanece N/D**, pois este backend não tem uma fonte documentada para esse sensor nas GeForce comuns. A leitura do núcleo não é usada como substituta. Demais leituras indisponíveis também mostram N/D.

As curvas são controladas pelo aplicativo, com intervalo nominal de um segundo. Ao fechar, o acompanhamento da temperatura termina e permanece a última velocidade de fan solicitada. Para manter uma curva dinâmica e sua proteção térmica, deixe o aplicativo aberto (pode estar minimizado). Reinicializações do Windows/driver ou outro programa podem alterar os ajustes; esta mudança impede os resets emitidos pelo aplicativo, sem gravar configurações no firmware.

Falhas na leitura de temperatura ou no controle de fan durante a execução provocam novas solicitações de 100% de ventilação, sem reset dos ajustes. Uma nova aplicação da curva ou Reset GPU encerra esse modo de proteção. Se Apply falhar, a sequência é interrompida e o log identifica o erro; os comandos já aceitos permanecem aplicados. Para desfazê-los, utilize Reset GPU. Um reset solicitado explicitamente que falhar pode ser tentado novamente pelo botão.


## Arquivos e compilação

O registro fica em `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\application.log`; no modo de demonstração, `demo.log`. O build não remove configurações nem perfis.

O projeto MSVC incorpora as otimizações `/O1`, `/OPT:REF`, `/OPT:ICF` e runtime `/MD` discutidas anteriormente. A execução dessa compilação pode exigir o Visual C++ Redistributable x64. Para recompilar, instale CMake e Visual Studio 2022 Build Tools com Desenvolvimento para desktop com C++ e Windows SDK, depois execute `build_windows.bat`:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

A compilação cruzada desta entrega usa Zig 0.14.1, a partir de `src`:

```bat
zig rc /fo app.res app.rc
zig c++ -target x86_64-windows-gnu -std=c++17 -Os -Wall -Wextra -municode -Wl,--subsystem,windows main.cpp app.res -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdi32 -o ../dist/NvidiaOC.exe
```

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

## Validação

Executável Windows x64 compilado sem avisos. **107 verificações passaram**, incluindo persistência por GPU, campos incompletos/vazios, desmarcar a preferência, conversão positiva/negativa de memória, migração de perfis, cinco pontos, interpolação, perda do sensor e restauração. Os testes também verificam traduções, preferência de idioma independente dos campos, compatibilidade com configurações antigas, preservação dos perfis e dos nomes de arquivo, a persistência da opção de iniciar com o Windows, além de que fechamento, destruição e falhas de aplicação não chamam reset, incluindo várias GPUs e ambas as posições da opção de manter valores.

A interface e os controles giratórios não foram executados visualmente em Windows neste ambiente, nem foi possível testar uma GPU NVIDIA real. A compatibilidade de driver, a aparência na escala de tela utilizada e a estabilidade do overclock precisam ser verificadas no computador de destino.

## Referências

- [nvidia-smi](https://docs.nvidia.com/deploy/nvidia-smi/index.html)
- [NVML Device Commands](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceCommands.html)
- [NVML Device Queries](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceQueries.html)
- Headers incluídos: NVML 13.0.39 e nlohmann/json 3.11.3. Licenças e avisos em `THIRD_PARTY_NOTICES.txt`.
