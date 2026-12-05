#include "motor/arquivo.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void conferir(bool certo, const char* mensagem) {
    if (!certo) {
        throw std::runtime_error(mensagem);
    }
}

void migrarLegado() {
    std::istringstream legado("ovelhas-1\n4\n-\n");
    const auto j = lerJornada(legado);
    conferir(j.historia() == 4 && j.sinais() == 4, "A migração deve preservar as quatro vitórias.");
    conferir(j.selecao == LicaoId{4, Grau::vigilia}, "O legado deve retomar na primeira sala incompleta.");
    conferir(j.stats({0, Grau::vigilia}).primeiroAcerto == 0, "O legado não tem estatísticas de tentativa.");
    conferir(j.liberada({3, Grau::eco}) && !j.liberada({3, Grau::aurora}), "Os graus devem abrir um de cada vez.");
}

void retomarJornada() {
    Jornada j;
    const LicaoId primeira{0, Grau::vigilia};
    const LicaoId segunda{0, Grau::eco};
    conferir(!j.liberada(segunda), "Eco começa bloqueado.");
    j.stats(primeira).conferir(false);
    j.stats(primeira).conferir(true);
    j.stats(primeira).conferir(true);
    conferir(j.liberada(segunda) && j.stats(primeira).primeiroAcerto == 2,
             "Rejogar não pode apagar o primeiro acerto.");
    j.selecao = segunda;
    j.dentroDeSala = true;
    j.viuPrefacio = true;
    j.bancada(segunda).texto = "SELECT 'uma frase\ncom aspas \"internas\"';";
    j.bancada(segunda).comandos = {"BEGIN;", "UPDATE reparos SET status='fila';"};
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.dentroDeSala && recuperada.selecao == segunda, "Restaurar sala e grau.");
    conferir(recuperada.bancada(segunda).texto == j.bancada(segunda).texto, "Restaurar o SQL de várias linhas.");
    conferir(recuperada.bancada(segunda).comandos == j.bancada(segunda).comandos, "Restaurar o roteiro da bancada.");
    conferir(recuperada.stats(primeira).primeiroAcerto == 2, "Restaurar as estatísticas.");
}
}

int main() {
    try {
        migrarLegado();
        retomarJornada();
    } catch (const std::exception& erro) {
        std::cerr << erro.what() << '\n';
        return 1;
    }
}
