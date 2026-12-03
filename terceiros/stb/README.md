# STB (código de terceiros)

Bibliotecas *header-only* de Sean Barrett, obtidas em <https://github.com/nothings/stb>. Elas são usadas **apenas** para ler e gravar arquivos de imagem; todo o processamento é código do projeto.

| Arquivo | Versão | Uso no projeto |
| --- | --- | --- |
| `stb_image.h` | 2.30 | Leitura de PNG, JPEG e BMP |
| `stb_image_write.h` | 1.16 | Gravação das saídas em PNG |

**Licença:** domínio público ou MIT, à escolha (ver o final de cada arquivo).

Os arquivos não devem ser editados. Os warnings deles são suprimidos no `Makefile` incluindo esta pasta com `-isystem`.
