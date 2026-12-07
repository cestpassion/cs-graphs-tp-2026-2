# Compilador e flags
CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
CPPFLAGS:= -Isrc -isystem stb

# Pasta de compilação
BUILD := build

# Compatibilidade entre Windows e Linux
ifeq ($(OS), Windows_NT)
	EXE := .exe
	CRIAR_BUILD = if not exist $(BUILD) mkdir $(BUILD)
	REMOVER_BUILD = if exist $(BUILD) rmdir /S /Q $(BUILD)
	EXECUTAR = $(subst /,\,$<)
else
	EXE := 
	CRIAR_BUILD = mkdir -p $(BUILD)
	REMOVER_BUILD = rm -rf $(BUILD)
	EXECUTAR = ./$<
endif

# Arquivos fonte compartilhados
FONTES := src/imagem/Imagem.cpp
FONTES += src/imagem/Filtros.cpp
FONTES += src/imagem/Visualizacao.cpp
FONTES += src/app/Saidas.cpp
FONTES += $(wildcard src/app/Opcoes.cpp)
FONTES += src/grafo/GrafoImagem.cpp
FONTES += src/grafo/ConjuntosDisjuntos.cpp
FONTES += src/grafo/FilaPrioridade.cpp
FONTES += src/grafo/Kruskal.cpp
FONTES += src/segmentacao/Felzenszwalb.cpp
FONTES += src/app/AppFH.cpp
FONTES += src/segmentacao/Cousty.cpp
FONTES += src/app/AppCousty.cpp

# Arquivos de teste
TESTES := testes/teste_imagem.cpp
TESTES += testes/teste_grafo.cpp
TESTES += testes/teste_estruturas.cpp
TESTES += testes/teste_visualizacao.cpp
TESTES += testes/teste_felzenszwalb.cpp
TESTES += testes/teste_cousty.cpp

# Arquivos de cabeçalho
CABECALHOS := $(wildcard src/*/*.hpp testes/*.hpp stb/*.h)

ALVOS_TESTES := $(patsubst testes/teste_%.cpp,teste-%,$(TESTES))

.PHONY: all testes experimentos limpar verificar-imagem $(ALVOS_TESTES)

# Compilação principal
all: $(BUILD)/grafoseg$(EXE)

# Criação da pasta build
$(BUILD):
	$(CRIAR_BUILD)

# Gera executável principal
$(BUILD)/grafoseg$(EXE): src/app/main.cpp $(FONTES) $(CABECALHOS) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) -o $@ -static

# Compila os testes
$(BUILD)/teste_%$(EXE): testes/teste_%.cpp $(FONTES) $(CABECALHOS) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) -o $@ -static

# Executa todos os testes
testes: $(ALVOS_TESTES)

# Executa um teste especifico
$(ALVOS_TESTES): teste-%: $(BUILD)/teste_%$(EXE)
	$(EXECUTAR)

# Verifica o código de imagem sem gerar executável
verificar-imagem:
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fsyntax-only src/imagem/Imagem.cpp

# Experimentos
experimentos: all 
	@echo Script de experimentos ainda nao integrado. 
	@exit 1

# REmove os arquivos compilados
limpar: 
	$(REMOVER_BUILD)
