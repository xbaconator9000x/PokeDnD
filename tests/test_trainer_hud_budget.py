"""Keep both trainer resources visible even with the follower selected."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


class TrainerBudget(unittest.TestCase):
    def test_display(self):
        root = Path(__file__).resolve().parents[1]
        hud = (root / "integration/emerald/pokednd_hud.c").read_text()
        self.assertIn("human = &battle->units[sHumanId];", hud)
        self.assertIn("L:ACTION R:BONUS", hud)
        labels = "".join(re.findall(
            r"static const u8 sTxt(?:Action|Bonus)\[\] = _\(.*?\);", hud))
        start = hud.index("StringCopy(line, sTxtAction);")
        end = hud.index("AppendNumber(line, human->bonus);", start)
        program = """
#include "d20.h"
#include <string.h>
#include <stdio.h>
#include <assert.h>
#define _(s) s
#define u8 char
#define StringCopy strcpy
#define StringAppend strcat
static void AppendNumber(char *line, int value) {
    sprintf(line + strlen(line), "%d", value);
}
""" + labels + """
static void check(int a, int b, const char *expected) {
    D20Unit trainer = {.action=a, .bonus=b};
    const D20Unit *human = &trainer;
    char line[76];
""" + hud[start:hud.index(";", end)+1] + """
    assert(strcmp(line, expected)==0);
}
int main(void) {
    check(0,0," ACT:0 BON:0");
    check(0,1," ACT:0 BON:1");
    check(1,0," ACT:1 BON:0");
    check(1,1," ACT:1 BON:1");
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "budget"
            subprocess.run(["cc", "-std=c99", "-Wall", "-Werror", "-I",
                            str(root / "include"), "-x", "c", "-", "-o", str(exe)],
                           input=program, text=True, check=True)
            subprocess.run([str(exe)], check=True)
