// Teste pentru regulile jocului și AI, care rulează pe CALCULATOR (nu pe ESP32).
// Din folderul portarul-ai:
//   g++ -std=c++17 -I poarta -I tabela teste/test_logica/test_logica.cpp poarta/ai.cpp tabela/joc.cpp -o /tmp/test_logica && /tmp/test_logica
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "ai.h"
#include "joc.h"

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("  ESUAT: %s\n", msg); failures++; } else printf("  ok: %s\n", msg); } while (0)

static Joc play(Mode mode, std::initializer_list<int> shots) {
  Joc j;
  j.start(mode, 5);
  for (int s : shots) j.record(s == 1);
  return j;
}

static float rnd() { return (rand() % 1000000) / 1000000.0f; }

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

  printf("AI\n");
  {
    const uint8_t cover[NUM_DIVES] = {(1 << 1) | (1 << 4), 1 << 0, 1 << 3, 1 << 2, 1 << 5};
    PortarAI ai(cover);
    float p[NUM_ZONES];
    ai.predict(0, p);
    float sum = 0;
    for (float x : p) sum += x;
    CHECK(sum > 0.999f && sum < 1.001f && p[3] > 0.16f && p[3] < 0.17f, "fara date: toate zonele ~17%");

    // Jucătorul trage mereu stânga-jos (zona 3) și marchează
    for (int i = 0; i < 4; i++) {
      ai.predict(0, p);
      ai.learn(0, OUT_GOAL, 3, DIVE_CENTER, p);
    }
    ai.predict(0, p);
    printf("    dupa 4 suturi stanga-jos, AI-ul crede %.0f%% stanga-jos\n", p[3] * 100);
    CHECK(p[3] > 0.5f, "dupa 4 suturi in acelasi colt, probabilitatea acolo trece de 50%");

    int left = 0;
    srand(1);
    for (int i = 0; i < 1000; i++) left += ai.chooseDive(p, rnd(), rnd()) == DIVE_LEFT_LOW;
    printf("    plonjeaza stanga-jos in %d din 1000 de incercari\n", left);
    CHECK(left > 600, "portarul plonjeaza de cele mai multe ori stanga-jos");

    // Jucătorul 2 n-a tras deloc: pentru el contează doar memoria globală, nu tiparul lui J1
    float q[NUM_ZONES];
    ai.resetSession();
    ai.predict(1, q);
    CHECK(q[3] > q[0] && q[3] < p[3], "joc nou: memoria globala tine minte putin coltul, fara sa exagereze");

    // Tipar alternant: stânga-sus, dreapta-jos, stânga-sus, dreapta-jos...
    ai.resetAll();
    for (int i = 0; i < 4; i++) {
      ai.predict(1, q);
      ai.learn(1, OUT_GOAL, i % 2 ? 5 : 0, DIVE_CENTER, q);
    }
    ai.predict(1, q);   // ultimul a fost dreapta-jos (5), deci urmează stânga-sus (0)
    printf("    tipar alternant: stanga-sus %.0f%%, dreapta-jos %.0f%%\n", q[0] * 100, q[5] * 100);
    CHECK(q[0] > q[5], "observa tiparul: dupa dreapta-jos urmeaza stanga-sus");

    // La ratare nu învață nimic
    uint32_t before = ai.globalShots;
    CHECK(ai.learn(1, OUT_MISS, -1, DIVE_CENTER, q) == -1 && ai.globalShots == before, "la ratare nu invata nimic");
    // La paradă presupune zona cea mai probabilă dintre cele acoperite
    CHECK(ai.learn(1, OUT_SAVE, -1, DIVE_CENTER, q) == 1 || ai.learn(1, OUT_SAVE, -1, DIVE_CENTER, q) == 4,
          "la parada pe centru invata o zona din centru");
  }

  printf(failures ? "\n%d TESTE ESUATE\n" : "\nTOATE TESTELE AU TRECUT\n", failures);
  return failures ? 1 : 0;
}
