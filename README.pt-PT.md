> **ALPHA 7 / rl1:** ZIP portátil para testes com RecompLauncher. Easy Setup, arranque direto,
> dados em `recompdata` e SDK de conquistas integrado. As 51 regras continuam **por testar em jogo**;
> esta versão envia apenas resultados Casual. A entrada no catálogo e a lista online ainda
> precisam de submissão/aprovação. Ver [guia de integração](docs/RECOMPLAUNCHER.md).
> O ZIP público usa ícones simbólicos próprios e não inclui ROM, capturas/sprites ou som Xbox.

# PapriumPC-Achievements

**Versão: ALPHA 7 — experimental e incompleta.**

> **As conquistas ainda não foram validadas em jogo.**
> Podem não desbloquear ou desbloquear incorretamente.
> Os testes automáticos do código não confirmam os desbloqueios numa campanha real.

[English](README.md) · [Créditos e direitos de autor](CREDITS.md) · [GPL-3.0-or-later](LICENSE)

Launcher Windows e extensão de conquistas locais não oficial, baseada no
[Paprium on PC de Marsupial Solutions LLC](https://github.com/thekoalakoa/paprium-pc).
O nome é **PapriumPC-Achievements**. **ALPHA 7 é apenas a versão.**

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

**Nesta ALPHA 7, todas as condições de conquista devem ser consideradas por validar em jogo.**
Os testes sintéticos de regras/persistência e as verificações de interface/áudio não substituem uma campanha real.
Vários marcadores de chefes são provisórios. Rotas, finais, dificuldades, Spinal, Rondo/Arena e o desafio do
saxofonista precisam de validação completa. Quatro retratos de chefes continuam pendentes.

Ao reportar um problema, indica modo, dificuldade, fase e conquista esperada.
Não anexes ROMs, DLLs geradas, saves ou perfis pessoais a issues públicas.

## Compilar e utilizar

O código está neste repositório e os ZIP portáteis estão em [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases).
Fornece a tua própria ROM. O guia RecompLauncher explica a instalação e os testes da lista experimental.
Ver [instruções de compilação](docs/BUILD.md) e [ficheiros visuais/áudio locais](assets/README.md).
Num pacote local completo, abre `pc_port.exe`, seleciona a tua ROM e carrega em Jogar.
A ROM não precisa de ficar na raiz. Mantém o nome `pc_port.exe`.

[Guia em português](GUIA_CONQUISTAS_PT.txt) · [English guide](ACHIEVEMENTS_GUIDE_EN.txt)
