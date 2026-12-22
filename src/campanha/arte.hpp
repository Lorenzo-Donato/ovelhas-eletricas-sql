#pragma once

#include <string>
#include <string_view>
#include <vector>

// Arte em ASCII que não pertence a uma sala: abertura, chefes e finais.
// As animações são listas de quadros para Terminal::animar; o último quadro é a
// imagem que fica na tela (e a única mostrada quando a animação está desligada).

// Uma ovelha pula a cerca sob a lua. O último quadro é o logotipo.
std::vector<std::string> saltoDaOvelha();

// Reação curta de uma ovelha saltando com faíscas quando um poste ou sala acende.
std::vector<std::string> ovelhaComemorando();

// O retrato de cada chefe, mostrado ao abrir o confronto.
std::string_view arteDoChefe(int distrito);
// Pasta do sprite em pixel art do chefe no app Android (assets/sprites/<nome>).
std::string_view spriteDoChefe(int distrito);

// O retrato do chefe secreto de desempenho (O Devorador de Milissegundos).
std::string_view arteDoDevorador();

// Um lobo vestido com a lã de uma ovelha, mostrado quando a infiltração é detectada.
std::string_view arteDoLobo();

// As 24 fichas do rebanho, seis por baia (A a D). A ficha do lobo pisca e vira orelhas: /\/\.
std::vector<std::string> desmascarar(int idDoLobo);

// O facho do Farol varre o pasto e para apontado para o rebanho.
std::vector<std::string> varreduraDoFarol();

// O retrato do chefe se desfaz em estática, de cima para baixo.
std::vector<std::string> dissolver(std::string_view arte);

// A arte aparece de cima para baixo, uma linha por quadro, como um monitor ligando.
std::vector<std::string> revelar(std::string_view arte);

// A arte sem as quebras de linha que abrem e fecham um bloco R"ART(...)ART".
std::string_view semMargens(std::string_view arte);
