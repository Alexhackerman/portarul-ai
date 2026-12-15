# Sunetele

Modulul DY-SV8F are memorie internă de 8 MB. Se conectează la calculator cu un cablu micro-USB și apare ca un stick USB.

## Ce fișiere trebuie
| Fișier | Ce e | Când se aude |
|---|---|---|
| `00001.mp3` | fluierul arbitrului | „SUTEAZA!”, înainte de fiecare penalty |
| `00002.mp3` | galerie | la începutul meciului |
| `00003.mp3` | „GOOOL!” | la gol |
| `00004.mp3` | „ooh” | la paradă |
| `00005.mp3` | dezamăgire / fluierat | la ratare |
| `00006.mp3` | fragment din imnul Barcelonei (15–20 s) | la final, pentru câștigător sau record |
| `00007.mp3` | fluierul final | la final, când nu e nimic de sărbătorit |

Fișierele le alegeți voi. Câteva sfaturi ca să încapă și să sune bine:
- **Toate 7 la un loc sub ~6 MB.** Convertiți-le la MP3 mono, 64–96 kbps. Merge cu Audacity sau cu orice convertor online.
- **Scurtați-le:** 1–3 secunde efectele, maxim 20 de secunde imnul.

## Cum le copiați
1. **Ștergeți tot** ce e pe modul.
2. **Copiați fișierele unul câte unul, în ordine:** întâi `00001.mp3`, apoi `00002.mp3` și așa mai departe. Unele module numerotează melodiile după **ordinea în care au fost copiate**, nu după nume. Dacă le copiați în ordine, merge în ambele cazuri.
3. **Scoateți modulul în siguranță** (Eject), apoi deconectați cablul.
4. **Testați cu `teste/test_sunet`:** trimiteți 1…7 pe Serial Monitor și verificați că fiecare număr redă sunetul corect.
