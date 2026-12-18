"""Isolated synthetic tests. Run after building the Linux player."""
from pathlib import Path
import tempfile, os, json, socket, subprocess
root = Path(__file__).resolve().parents[1]
os.chdir(root)
machine = Path('out/linux/machine')
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    exe=folder/'test'
    def build(*args):
        subprocess.run(['gcc','-O1','-Itargets/pc','-Itargets/linux',
                        'targets/pc/pc_achievements.c','targets/pc/pc_achievements_game.c',
                        *args,'-o',exe],check=True)
    for name in ['pc_achievements_test','pc_achievements_game_test']:
        build(f'tests/{name}.c')
        subprocess.run([exe,folder],check=True)
    build('tests/linux_native.c','targets/linux/devices.c','targets/pc/pc_save.c',
          'targets/pc/pc_recomp.c',*(machine/'recomp').glob('*.o'),'-lSDL3','-lm')
    with socket.socket(socket.AF_UNIX) as server:
        path=str(folder/'sdk.sock')
        server.bind(path)
        server.listen()
        server.settimeout(4)
        env=dict(os.environ,RL_SESSION=path,SDL_JOYSTICK_HIDAPI='0',SDL_JOYSTICK_LINUX_CLASSIC='1')
        with subprocess.Popen([exe,folder/'test.sav',folder/'sdk.dat'],env=env) as child:
            with server.accept()[0] as conn:
                conn.settimeout(5)
                conn.sendall(b'{"t":"quiet"}\n{"t":"list","achievements":[]}\n')
                data=[json.loads(line) for line in conn.makefile()]
            assert child.wait(4)==0
        assert data[0]['game']=='papriumpc-achievements'
        assert any(m['t']=='save_loaded' for m in data)
        assert any(m['t']=='casual' for m in data)
        events=[m for m in data if m['t']=='event']
        assert len(events)==52 and len({m['name'] for m in events})==51
        assert sum(m.get('earlier',False) for m in events)==1
        print('PASS RecompAchievements SDK, 51 IDs, prior progress, save and Casual')
