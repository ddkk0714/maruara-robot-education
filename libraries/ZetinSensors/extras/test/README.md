# 로직 테스트 (PC에서, 아두이노 없이)
가짜 Arduino/Wire(mock)로 판별 로직만 검사합니다. 라이브러리를 고친 뒤 돌려보세요.
```
cd extras/test
g++ -std=c++11 -Imock -I../../src test.cpp -o test && ./test
```
