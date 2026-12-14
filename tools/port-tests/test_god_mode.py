from pathlib import Path
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[2]
source = (repo / 'Game/src/fate.c').read_text()


def extract_function(src: str, signature: str) -> str:
    start = src.index(signature)
    brace = src.index('{', start)
    depth = 0
    for pos in range(brace, len(src)):
        if src[pos] == '{':
            depth += 1
        elif src[pos] == '}':
            depth -= 1
            if depth == 0:
                return src[start:pos + 1]
    raise RuntimeError(f'unclosed function: {signature}')


def compile_run(name: str, code: str) -> None:
    with tempfile.TemporaryDirectory(prefix=f'fate-{name}-') as tmp:
        cfile = Path(tmp) / f'{name}.c'
        exe = Path(tmp) / name
        cfile.write_text(code)
        subprocess.run(
            ['gcc', '-std=gnu89', '-Wall', '-Wextra', '-Werror', '-o', str(exe), str(cfile)],
            check=True,
        )
        subprocess.run([str(exe)], check=True)


# Confirm the actual F8 scancode is consumed in the active Fate main loop.
assert 'if (KB_KeyPressed(sc_F8))' in source
f8_block = source[source.index('if (KB_KeyPressed(sc_F8))'):source.index('if (KB_KeyPressed(sc_F8))') + 180]
assert 'KB_ClearKeyDown(sc_F8)' in f8_block
assert 'fate_toggle_god_mode();' in f8_block
assert 'F1 overlay, F8 god mode' in source

status_fn = extract_function(source, 'static void fate_adjust_status_value(short delta)')
toggle_fn = extract_function(source, 'static void fate_toggle_god_mode(void)')
compile_run('god_mode', r'''
#include <stdio.h>
#include <string.h>
static long f_health_tenths;
static short f_armor_tenths;
static int f_player_dead;
static short f_difficulty_divisor;
static int f_god_mode;
static char f_msg[82];
static long f_msg_until;
static long totalclock;
''' + status_fn + '\n' + toggle_fn + r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL %s\n",m);return 1;} } while(0)
int main(void) {
    f_health_tenths = 250;
    f_armor_tenths = 100;
    f_player_dead = 0;
    f_difficulty_divisor = 2;
    f_god_mode = 0;
    totalclock = 1000;

    fate_toggle_god_mode();
    CHECK(f_god_mode == 1, "F8 turns god mode on");
    CHECK(strcmp(f_msg, "GOD MODE ON") == 0, "on message");
    CHECK(f_msg_until == 1360, "on message duration");

    fate_adjust_status_value(-1000);
    CHECK(f_health_tenths == 250 && f_armor_tenths == 100,
          "god mode blocks health and armor damage");
    CHECK(f_player_dead == 0, "god mode prevents death from damage");

    fate_toggle_god_mode();
    CHECK(f_god_mode == 0, "F8 turns god mode off");
    CHECK(strcmp(f_msg, "GOD MODE OFF") == 0, "off message");
    fate_adjust_status_value(-100);
    CHECK(f_health_tenths == 225 && f_armor_tenths == 75,
          "normal damage and armor split resumes after disabling god mode");

    f_health_tenths = 20;
    f_armor_tenths = 0;
    f_difficulty_divisor = 1;
    fate_adjust_status_value(-50);
    CHECK(f_player_dead == 1 && f_health_tenths == -1,
          "normal lethal damage still enters Fate death state");
    f_god_mode = 1;
    fate_adjust_status_value(1000);
    CHECK(f_player_dead == 1 && f_health_tenths == -1,
          "god mode does not resurrect a dead player");
    puts("god-mode harness: F8 toggle, damage immunity, armor, death and no-resurrection passed");
    return 0;
}
''')

print('Fate F8 god-mode regression test passed.')
