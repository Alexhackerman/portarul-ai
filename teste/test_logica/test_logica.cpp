// Teste pentru regulile jocului, care rulează pe CALCULATOR (nu pe ESP32).
// Din folderul portarul-ai:
//   g++ -std=c++17 -I tabela teste/test_logica/test_logica.cpp tabela/joc.cpp -o /tmp/test_logica && /tmp/test_logica
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "joc.h"

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("  ESUAT: %s\n", msg); failures++; } else printf("  ok: %s\n", msg); } while (0)

static Joc play(Mode mode, std::initializer_list<int> shots) {
  Joc j;
  j.start(mode, 5);
  for (int s : shots) j.record(s == 1);
  return j;
}


int main() {
  printf("Single player\n");
  {
    Joc j = play(MODE_SINGLE, {1, 0, 1, 1, 0});
    CHECK(j.over && j.goals[0] == 3 && j.kicks[0] == 5, "5 suturi, 3 goluri, jocul s-a terminat");
    Joc k = play(MODE_SINGLE, {1, 1, 1, 1});
    CHECK(!k.over && k.shooter == 0, "dupa 4 suturi jocul continua si trage tot jucatorul 1");
  }

  printf("1v1, seria normala (J1, J2, J1, J2, ...)\n");
  {
    // J1: G G G   J2: R R R  -> 3-0 după 3 șuturi fiecare: J2 nu mai poate egala (îi mai rămân 2)
    Joc j = play(MODE_VERSUS, {1, 0, 1, 0, 1, 0});
    CHECK(j.over && j.winner == 0, "3-0 dupa 3 runde: castiga J1 inainte de final");
    // J1 gol, J2 ratare, de 2 ori, apoi J1 gol: 3-0, J2 are 3 de tras, deci încă poate egala
    Joc k = play(MODE_VERSUS, {1, 0, 1, 0, 1});
    CHECK(!k.over && k.shooter == 1, "3-0 dar J2 mai are 3 suturi: jocul continua");
    Joc l = play(MODE_VERSUS, {1, 1, 1, 1, 1, 1, 1, 1, 1, 0});
    CHECK(l.over && l.winner == 0, "5-4 la final: castiga J1");
    Joc m = play(MODE_VERSUS, {1, 1, 0, 0, 1, 1, 0, 0, 1, 1});
    CHECK(!m.over && m.suddenDeath(), "3-3 dupa 5 runde: incepe moartea subita");
  }

  printf("1v1, moartea subita\n");
  {
    Joc j = play(MODE_VERSUS, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, /*SD*/ 1, 1, 0, 1});
    CHECK(j.over && j.winner == 1, "egal in prima pereche, J2 castiga a doua pereche");
    Joc k = play(MODE_VERSUS, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, /*SD*/ 0});
    CHECK(!k.over && k.shooter == 1, "J1 rateaza in moartea subita: J2 tot trebuie sa traga");
    Joc l = play(MODE_VERSUS, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, /*SD*/ 1, 0});
    CHECK(l.over && l.winner == 0, "J1 marcheaza, J2 rateaza: castiga J1");
  }

  printf(failures ? "\n%d TESTE ESUATE\n" : "\nTOATE TESTELE AU TRECUT\n", failures);
  return failures ? 1 : 0;
}
