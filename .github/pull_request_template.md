## O que este PR faz

<!-- Uma ou duas frases. -->

Closes #

## Como foi testado

- [ ] `make` sem warnings
- [ ] `make testes` passando (CI verde)
- [ ] Os testes novos verificam **propriedades** do método, e não só tamanhos de vetor

## Contratos (README → Convenções)

- [ ] Funções recebem a entrada por `const&` e não a modificam
- [ ] Segmentadores devolvem `Rotulos` contíguos `0..R-1` (exceção documentada: IFT)
- [ ] Saídas gravadas por `caminhoSaida(...)`, em RGB e sem canal alfa
- [ ] Erros retornam código de saída ≠ 0, com mensagem clara

## Qualidade

- [ ] Código formatado com o `.clang-format` do repositório
- [ ] Sem código morto nem `cout` de depuração; comentários técnicos e objetivos
- [ ] README atualizado, se a CLI ou a forma de uso mudou

## Relatório (se o PR mexe em texto, figuras ou resultados)

- [ ] Toda afirmação sobre resultados aponta para uma figura ou tabela **e** bate com `resultados/metricas.csv`
- [ ] Legendas com parâmetros (`k`, `σ`, tamanho mínimo, `λ`, vizinhança, cinza/cor) e número de regiões
- [ ] Definições conferidas no artigo original

## Evidências para a revisão

<!-- Imagens de saída, tempos medidos, saída do make testes... -->
