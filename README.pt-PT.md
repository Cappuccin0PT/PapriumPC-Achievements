> **ALPHA 7.9:** ZIP portátil para testes com RecompLauncher. Easy Setup, o mesmo menu de arranque,
> dados em `recompdata` e SDK de conquistas integrado. As 51 regras continuam **por testar em jogo**;
> esta versão envia apenas resultados Casual. A entrada no catálogo foi aceite; a lista online ainda
> precisa de testes e aprovação. Ver [guia de integração](docs/RECOMPLAUNCHER.md).
> O ZIP público usa ícones simbólicos próprios e não inclui ROM, capturas/sprites ou som Xbox.

# PapriumPC-Achievements

<a href="https://recomplauncher.com/game/papriumpc-achievements"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**Versão: ALPHA 7.9 — experimental e incompleta.**

> **As conquistas ainda não foram validadas em jogo.**
> Podem não desbloquear ou desbloquear incorretamente.
> Os testes automáticos do código não confirmam os desbloqueios numa campanha real.

[English](README.md) · [Créditos e direitos de autor](CREDITS.md) · [GPL-3.0-or-later](LICENSE)

Launcher Windows e extensão de conquistas locais não oficial, baseada no
[Paprium on PC de Marsupial Solutions LLC](https://github.com/thekoalakoa/paprium-pc).
O nome é **PapriumPC-Achievements**. **ALPHA 7.9 é apenas a versão.**

A ALPHA 7.9 altera o teleporte assistido de **Bion Mart** para chegar diretamente à arena final, depois de carregar o cenário e aparecer um boss vivo. Salta as vagas de aproximação apenas neste atalho de teste; ainda tens de vencer o combate e esperar pelos resultados. Corrige também a projeção especial da introdução que o teleporte deixava ativa: era isso que deslocava a imagem da personagem ao andar para a frente. A reposição aplica-se a todos os destinos de teste de Bion Mart. Não é uma correção geral do modo 16:9.

A ALPHA 7.8 acrescenta **F10 → Teleports → Final trials** no perfil assistido: Rondo, Royale A e Funiculus. Simula os pré-requisitos ou o histórico anterior, mas ainda tens de terminar o segmento final de Solarium. Estes testes usam Hard ou superior e não validam um percurso completo. Para Rondo, apenas a cópia de teste recebe os tronos/missões preparados e a Arena é reposta como bloqueada; o próprio jogo tem de calcular o final e desbloqueá-la. Ativa o teste pessoal do rascunho no RecompLauncher. A deteção também passa a reconhecer a Arena gravada depois dos resultados.

O teleporte de Bion Mart executa as duas transições de recursos e entra na arena com o boss ainda por derrotar. Ativa também Streets of Nostalgia e Forgotten Desert em F10 → Teleports → Secrets, no perfil de teste assistido. Move a personagem depois de chegar e usa um slot novo se a descoberta já estiver gravada. Os desbloqueios e o envio pelo SDK continuam a precisar de teste em jogo.

## Como jogar

1. Descarrega o ZIP portátil Windows x64 em [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases) e extrai a pasta completa.
2. Abre `Paprium.exe` e seleciona a tua própria ROM suportada (`.bin`, `.md`, `.gen` ou `.smd`). Não precisa de ficar na raiz.
3. Carrega em Jogar; F10 abre Continuar, Opções e Conquistas. No RecompLauncher, a instalação normal e a configuração fácil abrem este mesmo menu.

A ALPHA 7.8 reutiliza a cópia guardada após atualizações, mesmo sem a ROM externa.
Só Windows nativo foi testado. Linux, Proton, Steam Deck e macOS continuam por testar.
O projeto está no catálogo RecompLauncher; a lista de 51 conquistas continua em rascunho de teste.
Ver o [relatório de conformidade](docs/RECOMPLAUNCHER_REPORT.md).

## Créditos

**Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.**

**Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.**

**Launcher e conquistas locais por [Cappuccin0PT](https://github.com/Cappuccin0PT).**

O port, tradutor, runtime e implementação da consola/cartucho pertencem aos autores originais.
O histórico Git, a licença e os avisos originais foram preservados.
Ver [CREDITS.md](CREDITS.md), [THIRD_PARTY.md](THIRD_PARTY.md) e [README original](UPSTREAM_README.md).
O jogo, ROM, logótipo, sprites e restantes materiais não passam a ser GPL por estarem associados ao launcher.
Não é um projeto oficial da WaterMelon ou da equipa do port original.

## Funcionalidades desta base

- Selecionar a ROM e preparar o jogo localmente com o construtor original.
- Launcher, partida e F10/Continuar na mesma janela, com seletor PT/EN.
- 51 definições experimentais de conquistas, galeria com ícones e progresso local.
- Avisos e som de desbloqueio com volume/silenciar do jogo.
- Margens pretas e overlay lateral opcional em **Opções → Vídeo → Ativar overlay lateral**.
- Dados separados em `%LOCALAPPDATA%\Paprium PC Local`, mantendo o progresso das versões locais anteriores.

O overlay só apresenta a arte lateral, sem a moldura cinzenta ou o efeito CRT da referência.
Os materiais visuais e o som são ficheiros locais separados, não incluídos no repositório de código.
O SDK RecompLauncher está integrado para testes Casual; a lista online precisa de aprovação. RetroAchievements não está integrado.

## Estado das conquistas

**Nesta ALPHA 7.8, todas as condições de conquista devem ser consideradas por validar em jogo.**
Os testes sintéticos de regras/persistência e as verificações de interface/áudio não substituem uma campanha real.
Vários marcadores de chefes são provisórios. Rotas, finais, dificuldades, Spinal, Rondo/Arena e o desafio do
saxofonista precisam de validação completa. A versão distribuída usa ícones simbólicos para as conquistas.

Ao reportar um problema, indica modo, dificuldade, fase e conquista esperada.
Não anexes ROMs, DLLs geradas, saves ou perfis pessoais a issues públicas.

## Compilar e utilizar

O código está neste repositório e os ZIP portáteis estão em [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases).
Fornece a tua própria ROM. O guia RecompLauncher explica a instalação e os testes da lista experimental.
Ver [instruções de compilação](docs/BUILD.md) e [ficheiros visuais/áudio locais](assets/README.md).
Num pacote local completo, abre `Paprium.exe`, seleciona a tua ROM e carrega em Jogar.
A ROM não precisa de ficar na raiz. Mantém o nome `pc_port.exe`.

[Guia em português](GUIA_CONQUISTAS_PT.txt) · [English guide](ACHIEVEMENTS_GUIDE_EN.txt)

O teste assistido está nas **Definições → Testing** do jogo no RecompLauncher. Ativa primeiro o teste pessoal do rascunho. Este modo usa progresso separado e ajudas de vida, comprimidos e vidas. Vê [Testing](docs/TESTING.md#assisted-gameplay-qa-alpha-73).


## Alterações ALPHA 7.8

O panorama passa a ler o mapa completo do primeiro plano e a desenhar as partes dos sprites que ultrapassam a antiga borda. O HUD mantém-se centrado. O fundo distante recebe um zoom proporcional com corte vertical: não é esticado, mas o seu enquadramento muda. A geometria do primeiro plano e as personagens mantêm a escala original.

**O 16:9 continua experimental e desligado por defeito.** Ativa em F10 → Opções → Video. Respeita a área preparada da cena; salas estreitas/fixas e efeitos incompatíveis regressam automaticamente a 4:3. Ainda podem existir defeitos específicos de algumas cenas: não é uma garantia de widescreen perfeito em todo o jogo.

As correções de conquistas e os teleportes da 7.5 continuam disponíveis. O renderer não escreve na memória do jogo, nos saves ou no progresso de conquistas.
