#include <cstdint>
#include <filesystem>
#include <vector>

#include "imagem/Imagem.hpp"
#include "stb_image_write.h"
#include "verifica.hpp"

namespace{
    void testeLuminancia(){
        Imagem img;
        img.largura = 1;
        img.altura = 1;
        img.canais = 3;
        img.dados = {255, 128, 0}; //laranja

        const Imagem cinza = img.emCinza();
        VERIFICA_IGUAL(cinza.canais, 1);
        VERIFICA_IGUAL(cinza.largura, 1);
        // 0,299*255 + 0,587*128 + 0,114*0 = 151,38
        VERIFICA_IGUAL(static_cast<int>(cinza.valor(0,0,0)), 151);
    }

    void testeValorEDefinir(){
        Imagem img;
        img.largura = 2;
        img.altura = 2;
        img.canais = 3;
        img.dados.assign(2*2*3, 0);

        img.definir(1,1,2,200);
        VERIFICA_IGUAL(static_cast<int>(img.valor(1,1,2)), 200);
        VERIFICA_IGUAL(static_cast<int>(img.valor(1,1,1)), 0);
        VERIFICA_IGUAL(static_cast<int>(img.dados[(1*2+1)*3+2]), 200);
    }

    void testarSalvarECarregar(){
        Imagem img;
        img.largura = 3;
        img.altura = 2;
        img.canais = 3;
        for(int i = 0; i < 3 * 2 *3; i++){
            img.dados.push_back(static_cast<std::uint8_t>(i*10));
        }

        const std::string caminho = "build/tmp_teste/imagem.png";
        VERIFICA(img.salvar(caminho));

        const auto lida = Imagem::carregar(caminho);
        VERIFICA(lida.has_value());
        if(lida){
            VERIFICA_IGUAL(lida->largura, 3);
            VERIFICA_IGUAL(lida->altura, 2);
            VERIFICA_IGUAL(lida->canais, 3);
            VERIFICA(lida->dados == img.dados);
        }
        std::filesystem::remove_all("build/tmp_teste");
    }

    void testeRgbaViraTresCanais(){
        const std::vector<std::uint8_t> rgba = {10, 20,30,255, 40, 50, 60, 128};
        std::filesystem::create_directories("build/tmp_teste");
        const std::string caminho = "build/tmp_teste/rgba.png";
        VERIFICA(stbi_write_png(caminho.c_str(), 2, 1, 4, rgba.data(), 2*4) != 0);

        const auto lida = Imagem::carregar(caminho);
        VERIFICA(lida.has_value());
        if(lida){
            VERIFICA_IGUAL(lida->canais, 3);
            VERIFICA_IGUAL(static_cast<int>(lida->valor(1,0,0)), 40);
            VERIFICA_IGUAL(static_cast<int>(lida->valor(1,0,2)), 60);
        }
        std::filesystem::remove_all("build/tmp_teste");
    }
}

int main(){
    testeLuminancia();
    testeValorEDefinir();
    testarSalvarECarregar();
    testeRgbaViraTresCanais();
    return resultadoVerifica();
}