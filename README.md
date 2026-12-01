# TDE1 de Computacao Grafica

Solucao dos quatro exercicios da **Lista de Exercicios 1**, integrada a `BaseAppOGL` fornecida no Drive da disciplina. Os arquivos de textura e `Casa.txt` estao em `Scenes/TDE1/Assets`; `TDE1-Enunciado.pdf` e uma copia do enunciado.

## Executar

1. Abra `BaseAppOGL.sln` no Visual Studio 2026.
2. Selecione **Debug | x64** e compile o projeto. O SDK necessario ja esta em `third_party/OpenGL_SDK`.
3. Execute pelo Visual Studio ou abra `bin/Debug/BaseAppOGL.exe`. O programa localiza os recursos tanto a partir da pasta do projeto quanto de `bin/Debug`.

O pacote da disciplina fornece bibliotecas de **Debug**. A configuracao `Release` da aplicacao base original usa caminhos e bibliotecas diferentes; use `Debug | x64` para esta entrega.

## Controles

| Tecla | Acao |
| --- | --- |
| `1` a `4` | Selecionar exercicio |
| `W`, `A`, `S`, `D`, `Q`, `E` | Mover a camera |
| Mouse | Olhar ao redor |
| `Shift` | Mover mais rapido |
| `C` | Reposicionar a camera |
| `R` | Reiniciar animacao ou simulacao |
| `Tab` | Liberar ou capturar o cursor |
| `Esc` | Sair |

## Exercicios

1. **Cena de inverno:** arvores criadas por `DrawTree(posicao, escala)` a partir de cilindros e cones; boneco de neve formado por esferas, cilindros e cone. Ele oscila continuamente entre -45 e +45 graus. A aplicacao base usa OpenGL Core e `CPrimitives`, o equivalente atual das primitivas GLAUX citadas no enunciado.
2. **Pilhas de cubos:** um novo cubo de lado 1 e gerado a cada segundo, com cor aleatoria, em uma das cinco pilhas que ainda tenha espaco. Cada pilha comporta dez cubos. Os cubos descem ate a posicao exata sobre o ultimo cubo; a simulacao reinicia quando as cinco pilhas ficam completas.
3. **Casa texturizada:** cena montada com `CasaAtlas.jpg`, `CRATE.BMP` e `grama.bmp` do pacote original. O atlas e usado em regioes distintas para paredes, porta, veneziana e telhado.
4. **Loader da casa:** `LoadHouse` le pares de linhas de `Casa.txt`: tres coordenadas da posicao e duas coordenadas UV por vertice. Cada grupo de tres vertices forma um triangulo. A malha tem 204 vertices e 68 triangulos; a textura e `CasaTex.jpg`.

Os quatro exercicios compartilham `TDE1Scene`, shaders GLSL e as classes existentes da aplicacao base. `CSceneManager` abre o exercicio 1 inicialmente e troca entre os exercicios pelas teclas numericas.

## Origem dos materiais

- Aplicacao Base OpenGL e OpenGL SDK: pasta da disciplina no Google Drive.
- Enunciado, `Casa.txt` e texturas: `TDE1/Lista de Exercicios 1.rar` na mesma pasta.
