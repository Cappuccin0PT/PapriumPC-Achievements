# BETA 9.2.1: experimental direct online multiplayer

Online multiplayer is experimental. A complete
Internet campaign has not been validated. Online play is not implemented in the
native Linux prototype; Linux online work is deferred.

## English: quick start

1. Both players extract the complete preview folder and open `Paprium.exe`.
   Each player supplies their own supported ROM. Both need the same runtime,
   ROM and generated game DLL; mismatches are refused before play.
2. Before starting an offline game, select **Online** on the launcher.
3. Choose how to play.
   - **Local network** — Choose **Create session > Local network** on one PC. On the other, select **Join LAN** and pick the host in the table. Anyone on the same private subnet can join. Use a trusted network. Discovery uses UDP 27889 and gameplay uses TCP 27888 by default. LAN hosting does not request UPnP. Skip step 4.
   - **Internet** — Choose **Create session > Online**. Once ready, use **Copy invitation** or **Copy for Discord** and share the invitation privately.
4. Your friend copies the link or the full Discord message and selects **Online > Paste and join**. To review first, press **Ctrl+V** on the main menu and **Enter** to join. **Advanced settings** contains manual IPv4, TCP port (default 27888), session code, buffer, Windows links and UPnP.
5. After compatibility checks, both games restart together in the same windows.
   The host controls player 1, the guest player 2. **Both use their own local
   Player 1 keyboard/controller bindings**; the guest does not need a second pad.
   Press your local Start/Enter to join the game's co-op normally.
6. **F10** opens the normal launcher menu. The other player waits once the small
   input buffer empties. Close the menu/Continue to resume. **Online > End
   session and exit** closes this instance. A lost connection ends the session;
   reconnecting in the middle of a fight is not supported in this preview.

Example invitation (the address and code below are placeholders):

```text
connectpapi://192.168.1.20:27888?code=0123456789abcdef0123456789abcdef
```

**Enable Windows links** registers the scheme for the current Windows user,
pointing to this extracted `Paprium.exe` and its data folder. It needs no admin
rights. This action is optional; pasting the link in Online always works.
**Remove association** removes only this installation's matching handler.
Re-enable the association after moving the preview to a different folder.
A URI activation starts a new instance; close an existing instance first.
Browsers/chat applications may require copying a custom link rather than clicking it.

With **Automatic NAT (UPnP): On**, the launcher discovers the router on its
current default IPv4 route. The worker runs in the background, requests a
**600-second TCP mapping**, verifies its exact client/port/ownership and finite
lease, and uses the router's public IPv4 in the invitation. It renews the mapping
before expiry while hosting. Cancel/exit requests ownership-checked removal.
A verified finite mapping also expires if the program stops renewing it.
Existing mappings are not overwritten or deleted. If the requested port is in
use, cancel and choose another. Permanent-only mappings are not created.
If removal cannot be confirmed, check the rule in the router.

This setup configures the router; it does not prove that the Windows firewall
or an upstream provider permits incoming gameplay. Allow Paprium on the
appropriate network when Windows asks. Only a friend outside the network can
validate Internet reachability end to end. Router mapping is **not** an Internet
connection test.

UPnP may be disabled/unavailable. A non-public WAN (including possible CGNAT or
another router) cannot be resolved by opening a rule on this router alone.
Use manual forwarding or a suitable virtual LAN/VPN in that case. The launcher
shows the problem and keeps the direct LAN/VPN connection available.
No router credentials, UPnP enabling, unrelated rules or firewall-policy changes
are performed automatically.

With automatic NAT **off**, the suggested IP is local and can be edited. For
LAN use the host's LAN IP; for VPN use its VPN IPv4. For manual Internet hosting,
enter the reachable public IPv4 and forward the chosen TCP port to the host PC.
The guest does not need to forward a port. No relay/public-room service is
included. Numeric IPv4 only; hostnames and IPv6 are not supported in this preview.

**Copy for Discord** copies a PT/EN message containing the actual connection
URL and quick instructions. Paste it into a private Discord message yourself;
the launcher does not send messages or access Discord accounts. Discord may not
make custom URI schemes clickable, so the copied message explains how to paste
the link into Paprium's Online screen. Both players need the same BETA 9.2.1 build
and their own ROM. This is separate from native Discord game invites/Rich Presence.

The host chooses an input buffer from 2 to 12 frames before creating the session
(default 6, about 100 ms). Both peers receive the same setting. This is delayed
lockstep over TCP, without rollback; high latency/loss can cause waits or stutter.
Start with 6, or try 8/10/12 on a higher-latency connection.

## Saves and achievements

The first hosted session is seeded from the host's loaded normal save. Later
hosted sessions use `online-host.sav` when present. Its size/format are checked.
The guest receives the initial SRAM copy; no ROM or translated code is transferred.
The game then runs independently on both PCs, exchanging buttons and state digests.

Changes go to **online-host.sav** and **online-guest.sav**, beside the selected
configuration, using the existing atomic-write/backup mechanism. Normal
`paprium.sav`, `conquistas.dat` and old test profiles are not online destinations.
Keep the host's online save to continue that shared campaign next time.
Close another Paprium instance using the same profile before hosting/joining.

Online sessions in this preview **do not unlock local achievements or send
RecompAchievements events**. Offline sessions retain their normal behavior and
the 51 existing achievement definitions. Online awards require separate validation.
The online console is fixed to standard Mega Drive, two six-button pads, no
CPU MATE/add-ons, cheats, forced stages or console resets. These options cannot
be changed mid-session; picture/audio options and local bindings remain usable.

Wrong invitation codes, different runtime/ROM/DLL identities, malformed records,
lost peers and divergent RAM/cartridge/clock digests stop the connection.
This is a direct connection using a random session code, not an encrypted relay.
Exchange invitations privately with the friend you intend to play with.

## Português: como testar

1. Nos dois PCs, extrai a pasta completa, abre `Paprium.exe` e prepara a tua ROM.
   Usa exatamente a mesma build nos dois lados.
2. Antes de carregar em Jogar, abre **Online**.
3. Escolhe como jogar.
   - **Rede local** — Num PC, escolhe **Criar sessão > Rede local**. No outro, escolhe **Juntar à rede local** e seleciona o anfitrião na tabela. Qualquer pessoa na mesma sub-rede privada pode entrar. Usa uma rede de confiança. A pesquisa usa UDP 27889 e o jogo usa TCP 27888 por defeito, sem pedir UPnP. Salta o passo 4.
   - **Internet** — Escolhe **Criar sessão > Online**. Aguarda a preparação do convite e usa **Copiar convite** ou **Copiar para Discord**. Partilha o convite em privado.
4. O outro jogador copia o link ou a mensagem completa do Discord e escolhe **Online > Colar e entrar**. Para confirmar primeiro, usa **Ctrl+V** no menu principal e **Enter** para entrar. Em **Opções avançadas** ficam o IPv4, a porta TCP (27888 por defeito), o código da sessão, a margem, os links do Windows e o UPnP.
5. O jogo reinicia nos dois PCs: anfitrião = jogador 1; convidado = jogador 2.
   Ambos usam os seus comandos locais do **Jogador 1**. Usa Start/Enter para
   entrar no co-op através do próprio jogo.
6. **F10** abre o menu; o outro jogador espera. **Continuar** retoma a partida.
   Em **Online > Terminar e sair**, fechas a sessão.

**Ativar links no Windows** é opcional e aplica-se apenas ao teu utilizador.
Se não ativares, basta colar o convite no launcher. Não deixes outra instância
aberta ao entrar por um link. **Ctrl+V** cola, **Ctrl+A** limpa o campo,
**Tab/Shift+Tab** ou setas mudam o foco e **Enter** ativa a ação selecionada.

Na mesma rede/VPN podes desligar o NAT automático e usar o IP local/da VPN.
Pela Internet, o UPnP tenta criar uma regra temporária de 10 minutos e obter
o IP público diretamente do router; renova-a durante a sessão e tenta removê-la
ao cancelar/sair. Preserva as regras existentes e recusa criar regras permanentes.
Com CGNAT ou outro NAT a montante poderá ser necessária uma VPN ou configuração
manual. Permite o jogo no firewall se o Windows pedir. A ligação entre duas
casas ainda precisa de teste real.

**Copiar para Discord** copia uma mensagem pronta, na língua selecionada, com o link
e instruções. Cola-a tu numa mensagem privada; o launcher não envia mensagens
em teu nome. O amigo pode colar o link no jogo mesmo que não seja clicável no Discord.

Os saves online são separados e as conquistas ficam desativadas no online
desta experiência. O offline mantém o seu funcionamento. Faz uma cópia de segurança de `recompdata` antes de atualizar.

## Developer validation

`python tests/test_net.py` uses two independent native processes and real loopback
sockets, without ROMs/saves/services. It covers ordered delayed inputs, matching
state digests, unequal peer speeds, identity/code rejection, deliberate divergence,
oversized records and strict invitation parsing. `python tools/test_source.py`
also runs it alongside the existing source checks.

`python tests/test_nat.py` drives the production UPnP worker and pinned library
against local fake SOAP routers. It checks finite leasing/renewal, ownership,
conflicts, non-public WANs, cancellation, ignored/permanent leases, failed cleanup,
foreign control URLs and timeouts. Its test-only router override is compiled out
of ordinary builds. Native per-user URI tests use an isolated registry key; no
real association is installed by the tests.

For developer headless runs, the runtime also accepts `--online-host PORT` or
`--online-join IPv4:PORT --online-code CODE`, with `--online-buffer 2..12` for the
host. These use the same handshake/reset/input path; ordinary users use Online.
Do not treat synthetic or loopback results as evidence of Internet reachability,
full-campaign correctness or online achievement eligibility.

Relevant platform documentation:
[Winsock nonblocking I/O](https://learn.microsoft.com/en-us/windows/win32/winsock/nonblocking-i-o-2),
[Windows application registration](https://learn.microsoft.com/en-us/windows/desktop/shell/app-registration),
[SDL text input](https://wiki.libsdl.org/SDL2/SDL_TEXTINPUT).

Original PC port: Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher, achievements and experimental direct-online integration: Cappuccin0PT.
Paprium and its artwork remain the property of their respective owners, including WaterMelon.
