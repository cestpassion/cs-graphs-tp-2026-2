# Integração dos módulos de saída (issue #8)

Os módulos de filtros, visualizações e métricas são independentes da CLI. Para concluir a issue, os segmentadores precisam ser integrados à aplicação: medir cada etapa com `std::chrono`, produzir os rótulos, chamar as visualizações e `caminhoSaida`, gravar os PNGs e registrar a medição em `--metricas`. O executável da base ainda só implementa `copia` e não faz essa integração.

`Semente` está em `src/segmentacao/Semente.hpp` para que a IFT e a visualização usem o mesmo tipo sem dependência circular. Na integração da issue #6, inclua esse cabeçalho em `IFT.hpp` em vez de definir o tipo novamente; combine a alteração com o responsável.

O mapa de valores retorna preto para infinitos, NaN e imagens constantes. As imagens de visualização têm sempre três canais. `registrarMedicao` acrescenta uma linha CSV, criando diretórios e cabeçalho quando necessário; não deve ser chamado simultaneamente por vários processos no mesmo arquivo.
