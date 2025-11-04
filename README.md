```bash
g++ -O3 -std=c++20 -march=native -o c4 connect4_minimax.cpp

./c4 "" 12

./c4 3342 14
```

* Depth 12–16 is usually quick; deeper searches get expensive but prune well due to ordering and immediate-win checks.
* The solver scores swift wins higher and swift losses worse (mate-distance style using `moves`).
* You can plug this engine into your HTML via a bridge (WebAssembly or a small server) later.
