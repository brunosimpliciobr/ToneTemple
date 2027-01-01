# ToneTemple 0.1.0

Amps, gabinetes e efeitos para guitarra e baixo. VST3 e Standalone para Windows.

## Começo rápido (sem instalar ferramentas): compilar pelo GitHub
1. Crie um repositório no GitHub (pode ser privado) e envie **o conteúdo desta pasta** (incluindo `.github`). O GitHub Desktop faz isso sem terminal.
2. Abra a aba **Actions**, escolha *Windows (VST3 + Standalone + MSI)* e aguarde terminar (**Run workflow** roda de novo).
3. Baixe o artefato **ToneTemple-Windows** no fim da página da execução. Dentro há o MSI, o `.vst3` e o `.exe`.

Repositórios privados têm uma cota mensal de minutos gratuitos no GitHub Actions.

## Compilar no seu PC
Instale:
- [Visual Studio Build Tools 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio), carga **Desenvolvimento para Desktop com C++**
- [CMake](https://cmake.org/download/) 3.22+ e [Git](https://git-scm.com/download/win)
- Só para o MSI: [.NET SDK](https://dotnet.microsoft.com/download) 8+

Extraia o zip em uma pasta curta, como `C:\Dev\ToneTemple`. No PowerShell:

```powershell
cd C:\Dev\ToneTemple
cmake --version; git --version; dotnet --version
cmake -S code -B build -A x64                     # baixa o JUCE 8.0.15 na primeira vez
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
dotnet tool install --global wix --version 5.0.2  # uma vez; reabra o PowerShell depois
powershell -ExecutionPolicy Bypass -File code\installer\build-msi.ps1
```

Saídas:
- VST3: `build\ToneTemple_artefacts\Release\VST3\ToneTemple.vst3`
- Standalone: `build\ToneTemple_artefacts\Release\Standalone\ToneTemple.exe`
- MSI: `build\ToneTemple-0.1.0-x64.msi`

Depois de mudar o código, repita o `cmake --build` e o script do MSI.

## Usar no Ableton Live 12
1. Instale o MSI (padrão do VST3: `C:\Program Files\Common Files\VST3`).
2. Em *Settings > Plug-Ins*, ative a pasta VST3 do sistema e clique em *Rescan*.
3. Coloque o ToneTemple em uma faixa de áudio. **Entrada** vem em *Mono (esquerda)*; troque se o instrumento estiver no canal direito.

No Standalone, o áudio de entrada começa mudo para evitar microfonia: desmarque *Mute audio input* nas opções e escolha um driver ASIO.

## Na interface
- Footswitch liga/desliga; clique abre os controles; arraste para mudar a ordem (dentro da mesma cadeia).
- **Cadeia > Dupla (A + B)** divide o sinal em dois caminhos independentes, com level, pan e inversão de fase.
- Cada bloco aparece uma vez por cadeia.
- No gabinete, **Carregar IR** usa uma captura sua (WAV/AIFF até 10 s; usa as primeiras 8192 amostras). O projeto guarda o caminho do arquivo, não o arquivo. Com IR ligado, *Mic* e *Distância* não têm efeito.

## Nomes e equivalências
| No plugin | Inspirado em |
|---|---|
| US Twin | Fender Twin Reverb (o reverb é o bloco PLATE) |
| US Bass | Fender Bassman |
| UK AC Top | Vox AC30 |
| UK 800 | Marshall JCM800 |
| Screamer 808 / Rodent | Ibanez TS808 / ProCo RAT |
| Squeeze / Chorus CE | Xotic SP Compressor / Boss CE-2 |
| Digital Delay / Plate | delay digital / reverb plate |

São aproximações originais, sem medição dos aparelhos reais. As marcas pertencem aos donos.

## Controles
Todos são automatizáveis. Controles sem unidade vão de 0 a 10. A ordem da cadeia é salva no projeto, mas não é automatizável.

| Bloco | Controle | Faixa | Inicial |
|---|---|---|---|
| SQUEEZE | Sensitivity | 0–10 | 5 |
| SQUEEZE | Blend | 0–10 | 10 |
| SQUEEZE | Volume | 0–10 | 5 |
| SQUEEZE | Hi/Mid/Lo | Lo, Mid, Hi | Mid |
| SCREAMER 808 | Overdrive | 0–10 | 3.5 |
| SCREAMER 808 | Tone | 0–10 | 5 |
| SCREAMER 808 | Level | 0–10 | 6 |
| RODENT | Distortion | 0–10 | 5 |
| RODENT | Filter | 0–10 | 4 |
| RODENT | Volume | 0–10 | 5 |
| AMP | Modelo | US Twin, UK AC Top, UK 800, US Bass | US Twin |
| AMP | Gain | 0–10 | 4 |
| AMP | Bass | 0–10 | 5 |
| AMP | Middle | 0–10 | 5 |
| AMP | Treble | 0–10 | 5.5 |
| AMP | Presence | 0–10 | 4 |
| AMP | Master | 0–10 | 5 |
| AMP | Saída | -18 a 18 dB | 0 dB |
| AMP | Bright | liga/desliga | desligado |
| AMP | Sag | 0–10 | 3 |
| AMP | Bias | 0–10 | 5 |
| AMP | Válvula de potência | Original, 6L6, EL34, EL84, 6V6 | Original |
| AMP | Válvula de pré | 12AX7, 5751, 12AY7, 12AT7, 12AU7 | 12AX7 |
| CABINET | Gabinete | Auto (do amp), 2x12 C12N, 2x12 D120, 2x12 Blue, 2x12 Greenback, 4x12 G12M, 4x12 V30, 4x12 G12T-75, 4x10 P10R, 1x15 Baixo | Auto (do amp) |
| CABINET | Mic centro-borda | 0–10 | 3.5 |
| CABINET | Distância | 0–10 | 2 |
| CABINET | Low cut | 20 a 500 Hz | 40 Hz |
| CABINET | High cut | 2000 a 20000 Hz | 12000 Hz |
| CABINET | Level | -18 a 18 dB | 0 dB |
| CABINET | Usar IR | liga/desliga | desligado |
| PARAMETRIC EQ | Low cut | 20 a 500 Hz | 20 Hz |
| PARAMETRIC EQ | Freq 1 | 40 a 1000 Hz | 150 Hz |
| PARAMETRIC EQ | Gain 1 | -15 a 15 dB | 0 dB |
| PARAMETRIC EQ | Q 1 | 0.3 a 8  | 0.9  |
| PARAMETRIC EQ | Freq 2 | 150 a 5000 Hz | 800 Hz |
| PARAMETRIC EQ | Gain 2 | -15 a 15 dB | 0 dB |
| PARAMETRIC EQ | Q 2 | 0.3 a 8  | 0.9  |
| PARAMETRIC EQ | Freq 3 | 800 a 12000 Hz | 3500 Hz |
| PARAMETRIC EQ | Gain 3 | -15 a 15 dB | 0 dB |
| PARAMETRIC EQ | Q 3 | 0.3 a 8  | 0.9  |
| PARAMETRIC EQ | High cut | 2000 a 20000 Hz | 20000 Hz |
| PARAMETRIC EQ | Level | -18 a 18 dB | 0 dB |
| CHORUS CE | Rate | 0–10 | 3.5 |
| CHORUS CE | Depth | 0–10 | 5 |
| CHORUS CE | Estéreo | 0–10 | 10 |
| DIGITAL DELAY | Time | 20 a 2000 ms | 380 ms |
| DIGITAL DELAY | Sync | liga/desliga | desligado |
| DIGITAL DELAY | Divisão | 1/4, 1/8 pontuada, 1/8, 1/4 tercina, 1/8 tercina, 1/16 | 1/8 pontuada |
| DIGITAL DELAY | Feedback | 0–10 | 3.5 |
| DIGITAL DELAY | Tone | 0–10 | 7 |
| DIGITAL DELAY | Mix | 0–10 | 3 |
| DIGITAL DELAY | Estéreo | 0–10 | 6 |
| PLATE | Decay | 0–10 | 5 |
| PLATE | Pre-delay | 0 a 200 ms | 20 ms |
| PLATE | Damping | 0–10 | 3.5 |
| PLATE | Mix | 0–10 | 2.5 |

Globais: Entrada (inicial Mono esquerda), Input e Output (±24 dB, 0), Cadeia (Simples), Level A/B (-24 a +12 dB, 0), Pan A/B (-1 a 1, 0), Inverter fase B (desligado). Cada bloco tem On; no início só Amp e Cabinet estão ligados. Na cadeia B o amp inicial é o UK AC Top.

## O que foi verificado
Em **Linux ARM64** (não em Windows):
- Compilação do VST3, do Standalone e dos testes.
- Testes de áudio: os 4 amps, cada bloco em 44,1/48/96 kHz com tamanhos de bloco variáveis, silêncio, bypass e latência, salvar/reabrir estado, carregamento de IR.
- `pluginval` nível 5 no VST3: aprovado.
- Capturas da interface.

**Ainda não verificado:** compilação com MSVC, geração e instalação do MSI, Ableton Live, e o som com um instrumento real.

Latência: cerca de 183 amostras (3,8 ms a 48 kHz), por causa da sobreamostragem; é informada à DAW.

## Assinatura e distribuição
O pacote **não é assinado**. O Windows pode mostrar o aviso do SmartScreen ("Mais informações > Executar assim mesmo" para o seu próprio build de teste). Para distribuir, assine o `.exe`, o binário dentro do `.vst3` e depois o MSI com um certificado de assinatura de código (SHA-256 com carimbo de tempo RFC 3161) e confira com `signtool verify /pa /v`. Mesmo assinado, o SmartScreen considera a reputação do editor.

Licenças: o JUCE é AGPLv3 ou comercial; o suporte ASIO também segue os termos da Steinberg. Confira antes de distribuir ou vender.

## Próximas fases (sugestão)
1. Ajuste de timbre dos 4 amps e gabinetes, com o seu retorno.
2. Amps: Deluxe, Princeton, Blues Deluxe, SuperSonic, DC30, Plexi, JTM45, Mark II/III/IV, Dual Rectifier, Two-Rock, Dumble, 5150 (e um de baixo estilo SVT, se quiser).
3. Os demais drives e fuzzes.
4. Modulações restantes, wahs, filtro e oitavador.
5. Delays (tape, analog, modulated, reverse, dual, ping-pong) e reverbs (spring, hall, modulated, shimmer).
6. Blocos repetidos na mesma cadeia e presets.
