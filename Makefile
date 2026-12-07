# Compilador e flags
CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
CPPFLAGS := -Isrc -isystem stb
LDFLAGS :=
# Flags somadas a CXXFLAGS sem substituí-las (o CI usa make FLAGS_EXTRA=-Werror)
FLAGS_EXTRA :=

# Pasta de compilação
BUILD := build

# Compatibilidade entre Windows (mingw32-make) e Linux (make)
ifeq ($(OS),Windows_NT)
    # Receitas sempre no cmd, mesmo com sh no PATH (Git Bash, MSYS2)
    SHELL := cmd.exe
    EXE := .exe
    # Executáveis sem dependência das DLLs do MinGW
    LDFLAGS += -static
    CRIAR_BUILD = if not exist $(BUILD) mkdir $(BUILD)
    REMOVER_BUILD = if exist $(BUILD) rmdir /S /Q $(BUILD)
    EXECUTAR = $(subst /,\,$<)
else
    EXE :=
    CRIAR_BUILD = mkdir -p $(BUILD)
    REMOVER_BUILD = rm -rf $(BUILD)
    EXECUTAR = ./$<
endif

# Fontes. Cada issue acrescenta só os seus .cpp, na lista certa:
#   FONTES:     módulos ligados ao executável e a todos os testes
#               (src/imagem, src/grafo, src/segmentacao e src/app/Saidas.cpp);
#   FONTES_APP: o que só o executável usa (src/app/main.cpp, Opcoes.cpp e App<Metodo>.cpp).
# Um teste que precise de uma fonte de FONTES_APP a declara junto da regra dos testes, abaixo.
FONTES := src/imagem/Imagem.cpp
FONTES += src/imagem/Filtros.cpp
FONTES += src/imagem/Visualizacao.cpp
FONTES += src/app/Saidas.cpp
FONTES += src/grafo/GrafoImagem.cpp
FONTES += src/grafo/ConjuntosDisjuntos.cpp
FONTES += src/grafo/FilaPrioridade.cpp
FONTES += src/grafo/Kruskal.cpp
FONTES += src/grafo/GrafoDirecionado.cpp
FONTES += src/segmentacao/Felzenszwalb.cpp
FONTES += src/segmentacao/Cousty.cpp
FONTES += src/segmentacao/IFT.cpp
FONTES += src/segmentacao/Arborescencia.cpp

FONTES_APP := src/app/main.cpp
FONTES_APP += src/app/Opcoes.cpp
FONTES_APP += src/app/AppFH.cpp
FONTES_APP += src/app/AppCousty.cpp
FONTES_APP += src/app/AppIFT.cpp
FONTES_APP += src/app/AppArborescencia.cpp

# Testes: testes/teste_<modulo>.cpp, executado por make teste-<modulo>
TESTES := testes/teste_imagem.cpp
TESTES += testes/teste_grafo.cpp
TESTES += testes/teste_estruturas.cpp
TESTES += testes/teste_visualizacao.cpp
TESTES += testes/teste_felzenszwalb.cpp
TESTES += testes/teste_cousty.cpp
TESTES += testes/teste_ift.cpp
TESTES += testes/teste_opcoes.cpp
TESTES += testes/teste_arborescencia.cpp

# Arquivos de cabeçalho
CABECALHOS := $(wildcard src/*/*.hpp testes/*.hpp stb/*.h)

ALVOS_TESTES := $(patsubst testes/teste_%.cpp,teste-%,$(TESTES))

.PHONY: all testes experimentos limpar $(ALVOS_TESTES)

# Compilação principal
all: $(BUILD)/grafoseg$(EXE)

# Criação da pasta build
$(BUILD):
	$(CRIAR_BUILD)

# Gera executável principal
$(BUILD)/grafoseg$(EXE): $(FONTES_APP) $(FONTES) $(CABECALHOS) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS_EXTRA) $(filter %.cpp,$^) -o $@ $(LDFLAGS)

# Compila os testes (sem as fontes do app)
$(BUILD)/teste_%$(EXE): testes/teste_%.cpp $(FONTES) $(CABECALHOS) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS_EXTRA) $(filter %.cpp,$^) -o $@ $(LDFLAGS)

# Um teste que precise de uma fonte de FONTES_APP a declara aqui como pré-requisito do seu
# executável, e a receita acima liga todos os .cpp dos pré-requisitos. A linha fica depois de
# all, que deve continuar sendo a primeira regra (o alvo padrão). Exemplo:
#   $(BUILD)/teste_opcoes$(EXE): src/app/Opcoes.cpp
$(BUILD)/teste_felzenszwalb$(EXE): src/app/AppFH.cpp
$(BUILD)/teste_arborescencia$(EXE): src/app/AppArborescencia.cpp
$(BUILD)/teste_cousty$(EXE): src/app/AppCousty.cpp
$(BUILD)/teste_ift$(EXE): src/app/AppIFT.cpp
$(BUILD)/teste_opcoes$(EXE): src/app/Opcoes.cpp

# Executa todos os testes: com -k, uma falha não interrompe os demais,
# e o make termina com erro se algum falhou
testes:
	$(MAKE) --no-print-directory -k $(ALVOS_TESTES)

# Executa um teste específico
$(ALVOS_TESTES): teste-%: $(BUILD)/teste_%$(EXE)
	$(EXECUTAR)

# Experimentos
# Regenera resultados/ (figuras, metricas.csv e curva_cousty.csv) a partir de dados/.
# No Windows, precisa do bash do Git no PATH.
experimentos: all
	bash scripts/experimentos.sh $(BUILD)/grafoseg$(EXE)

# Remove os arquivos compilados
limpar:
	$(REMOVER_BUILD)
