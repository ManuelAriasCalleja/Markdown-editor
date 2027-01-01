# Manual de utilização

O **md-editor** é um editor visual (WYSIWYG) de Markdown: você escreve e aplica
formatação sobre o texto já renderizado, sem ver o código. Ao salvar, o
documento é serializado de volta para Markdown puro.

## Índice

- [Abrir e salvar](#abrir-e-salvar)
- [Formatar o texto](#formatar-o-texto)
- [Títulos, listas e blocos](#titulos-listas-e-blocos)
- [Transformar o texto e a área de transferência](#transformar-o-texto-e-a-area-de-transferencia)
- [Links e imagens](#links-e-imagens)
- [Notas de rodapé](#notas-de-rodape)
- [Destaques, símbolos e atalhos de texto](#destaques-simbolos-e-atalhos-de-texto)
- [Snippets (fragmentos reutilizáveis)](#snippets-fragmentos-reutilizaveis)
- [Tabelas](#tabelas)
- [Fórmulas matemáticas](#formulas-matematicas)
- [Diagramas](#diagramas)
- [Verificação ortográfica](#verificacao-ortografica)
- [Localizar e substituir](#localizar-e-substituir)
- [Estrutura do documento](#estrutura-do-documento)
- [Estatísticas do documento](#estatisticas-do-documento)
- [Modo sem distrações](#modo-sem-distracoes)
- [Modo foco](#modo-foco)
- [Vista de código](#vista-de-codigo)
- [Exportar e imprimir](#exportar-e-imprimir)
- [Temas e aparência](#temas-e-aparencia)
- [Recuperação automática](#recuperacao-automatica)
- [Acessibilidade](#acessibilidade)
- [Atalhos](#atalhos)

## Abrir e salvar

- **Arquivo → Novo** (Ctrl+N) cria um documento vazio numa aba nova.
- **Arquivo → Novo a partir de modelo** cria um documento a partir de um esqueleto
  pronto a preencher. Os modelos estão agrupados por categoria (Pessoal, Programação,
  Ensino, Empresa, Escrita…).
- **Salvar como modelo…** salva o documento atual como um modelo seu (com nome e
  categoria); reaparece no menu acima junto aos de fábrica. **Gerenciar modelos…** (no fim
  desse menu) permite editá-los ou eliminá-los.
- **Arquivo → Abrir…** (Ctrl+O) abre um `.md` existente. A aplicação recorda os
  últimos abertos em **Arquivo → Abrir recentes**.
- **Arquivo → Importar** abre um documento de outro formato convertendo-o em Markdown
  numa nova aba sem título (o original não é tocado): **De HTML…** (uma página web),
  **De EPUB…** (um livro; os capítulos são lidos por ordem) e **Outros formatos
  (Pandoc)…** (DOCX, ODT, RTF, LaTeX, reStructuredText…, se o Pandoc estiver instalado).
  Funciona melhor com conteúdo simples; respeita o conjunto de caracteres declarado.
- **Salvar** (Ctrl+S) e **Salvar como…** (Ctrl+Shift+S) escrevem o documento em
  UTF-8. **Abrir a pasta do documento** abre a pasta do documento no gestor de
  arquivos.
- **Reverter para o salvo** descarta as alterações não salvas e recarrega o
  arquivo a partir do disco (pede confirmação). Só está disponível se o documento
  tiver arquivo e alterações pendentes.
- Se o arquivo mudar fora do editor, a aplicação detecta-o e, se não tiver
  alterações não salvas, recarrega-o; se tiver, pergunta o que fazer.
- **Texto simples**: os arquivos `.txt` (UTF-8 ou ASCII) abrem num editor de texto de
  largura fixa e são salvos **tal como estão**, sem interpretar nada como Markdown:
  mantêm-se os espaços, as quebras de linha e o seu tipo (Windows ou Unix). A formatação, o
  esquema e as vistas de Markdown não estão disponíveis neles. Para converter um em
  Markdown, salve-o com a extensão `.md`. **Arquivo → Novo texto simples** cria um do zero.
  Os arquivos de outras extensões (código, configuração…) abrem da mesma forma, mas sem
  corretor ortográfico.
  Se um `.txt` ou `.md` antigo não estiver em UTF-8, o programa explica-o e oferece
  convertê-lo, mostrando antes o resultado; o arquivo não muda até você salvá-lo.
- **Páginas HTML**: os `.html` e `.htm` são editados como código colorido, ao lado de uma
  visualização que se atualiza ao escrever (**Exibir → Vista dividida** a oculta ou mostra). A
  visualização é simplificada: HTML e CSS básicos, sem JavaScript nem conteúdo da Internet.
  **Abrir no navegador** mostra a página real, tal como está salva. Ao exportar ou imprimir
  sai a página, não o seu código.
- **Dados e configuração**: os `.json`, `.xml` (também `.xsd` e `.xsl`), `.dtd`, `.css`,
  `.yaml`, `.toml`, `.ini` e `.conf` são editados como código colorido e salvos tal como
  estão. Em JSON e XML, o primeiro erro é avisado enquanto você escreve: fica marcado no texto
  e a barra de status diz a linha e o motivo; clique para ir até lá.
- **Desenhos SVG**: os `.svg` são editados como XML, ao lado do desenho. A visualização é
  simplificada (sem animações nem imagens de outros arquivos); **Abrir no navegador** mostra-o
  tal como é.
- Também pode **arrastar e largar** um arquivo sobre a janela para o abrir.

### Abas (vários documentos)

Pode ter vários documentos abertos ao mesmo tempo, cada um na sua **aba**:

- **Novo** (Ctrl+N), **Novo a partir de modelo** e **Abrir** (Ctrl+O) criam uma
  aba (ou reutilizam a aba vazia inicial). Largar um arquivo também o
  abre numa aba; se já estiver aberto, salta para a sua.
- Mude de documento clicando na sua aba; arraste-os para os reordenar. Com
  o teclado, **Ctrl+Page Down / Ctrl+Page Up** (ou **Ctrl+Tab / Ctrl+Shift+Tab**)
  saltam para a aba seguinte ou anterior.
- **Fechar aba** (Ctrl+W) fecha a atual, perguntando se tem alterações não
  salvas. A última não se fecha: fica como documento novo.
- **Reabrir aba fechada** (Ctrl+Shift+R) reabre a última aba que fechou
  (apenas as que tinham arquivo no disco).
- A etiqueta mostra o nome do arquivo e um ponto (•) se houver alterações não
  salvas.
- O **clique direito** em uma aba oferece **Abrir a pasta do documento**, **Copiar
  nome do arquivo** e **Copiar caminho completo**.
- Ao fechar a aplicação, os documentos abertos são recordados e todos reabertos no
  arranque seguinte.

### *Front matter*

Se o documento começar com um bloco `---…---` (YAML) ou `+++…+++` (TOML), é
mantido tal como está ao salvar: não se vê no editor nem se edita. Serve para
metadados como `title`, `lang`, etc., usados na exportação.

## Formatar o texto

Selecione um fragmento e aplique a formatação com a barra de ferramentas ou o
menu **Formatar**:

- **Negrito** (Ctrl+B), **Itálico** (Ctrl+I), **Sublinhado** (Ctrl+U),
  **Tachado** (Ctrl+Shift+X).
- **Código em linha** (Ctrl+E) para fragmentos `monoespaçados`.
- **Link** (Ctrl+K): adiciona `[texto](url)` sobre a seleção.
- **Realçar** (Ctrl+Shift+H): envolve a seleção em `==marca==`; o texto aparece com
  fundo de realce. Como `==` não é sintaxe Markdown padrão, é salvo como texto
  literal.
- **Sobrescrito** (Ctrl+Shift+E) e **Subscrito** (Ctrl+Shift+-): elevam ou baixam o
  texto selecionado; salvos como `^texto^` e `~texto~` (estilo Pandoc).

Os botões da barra refletem a formatação ativa sob o cursor.

**Emparelhamento automático.** Ao escrever `(`, `[`, `{` ou `` ` `` fecha-se
sozinho o par e o cursor fica no meio; se houver texto selecionado, envolve-o. Se
escrever o fecho mesmo à frente do seu par, o editor «salta-o» em vez de o
duplicar.

**Regras de entrada.** No início de uma linha, escrever um marcador Markdown de bloco
seguido de um espaço transforma a linha no sítio (sem deixar o marcador): `#` …
`######` + espaço → título H1…H6; `>` → citação; `-`, `*` ou `+` → lista com
marcadores; `1.` (ou `1)`) → lista numerada. Produz o mesmo formato que a barra.
Dentro de uma lista, `[ ]` ou `[x]` + espaço → caixa de tarefa.

## Títulos, listas e blocos

- **Títulos** H1–H6 a partir de **Formatar → H1** … **H6** ou com Ctrl+1 … Ctrl+6.
  **Promover/rebaixar** o título no cursor um nível com
  Ctrl+Shift+[ / Ctrl+Shift+].
- **Listas**: com marcadores (Ctrl+Shift+U), numeradas (Ctrl+Shift+O) e de
  tarefas (Ctrl+Shift+T, com caixa). Premindo Enter
  no fim de um ponto cria-se automaticamente o seguinte; Enter num ponto vazio sai
  da lista. Um **clique na caixa** de uma tarefa marca-a ou desmarca-a.
- **Citação** (Ctrl+Shift+Q, `>` no início de um parágrafo) e **bloco de código**
  (Ctrl+Shift+K) aplicam-se a
  partir da barra; ambos voltam corretamente a Markdown. Com **Formatar →
  Linguagem do bloco…** escolhe a linguagem de um bloco de código (com o cursor lá
  dentro) para que a sua sintaxe seja realçada.
- Ao **passar o mouse** sobre um bloco de código, aparecem no canto superior direito a sua **linguagem** (clique para a alterar) e um botão para **copiar** o código.
- **Indentação**: **Formatar → Aumentar recuo** e **Diminuir recuo** (Ctrl+] / Ctrl+[)
  aninham listas e citações.

## Transformar o texto e a área de transferência

- **Editar → Transformar texto** muda a caixa do texto: **MAIÚSCULAS**,
  **minúsculas** e **Capitalizar palavras**. Atua sobre a seleção ou, se não houver
  seleção, sobre a palavra onde está o cursor.
- **Editar → Ordenar linhas** ordena alfabeticamente as linhas selecionadas. Aqui
  a seleção é necessária: sem ela não faz nada.
- **Tipografia inteligente** (no mesmo menu) converte na seleção os traços
  `--`/`---` em `–`/`—`, `...` em `…` e as aspas retas em tipográficas conforme o
  contexto.
- **Colar como texto simples** (Ctrl+Shift+V) cola sem formatação. **Colar como
  Markdown** (Ctrl+Alt+V) converte o conteúdo formatado da área de transferência
  (HTML) em Markdown em vez de incorporar a formatação da origem.
- **Copiar como HTML** copia a seleção (ou o documento) como HTML, para colar num
  email, num CMS, etc.
- **Copiar como Markdown** copia a seleção (ou o documento inteiro) como texto
  Markdown, para colar noutro editor de Markdown ou num campo de código.
- Ao colar um **URL** sobre uma seleção de texto, o texto fica ligado
  automaticamente.
- **Editar → Limpar Markdown** normaliza todo o documento de uma só vez: uniformiza
  os marcadores para `-`, recorta os espaços no fim de cada linha, colapsa as linhas
  em branco a mais e ajusta o espaço a seguir aos `#` dos títulos. É conservador:
  não toca no interior dos blocos de código.

## Links e imagens

- **Inserir → Link…** abre uma caixa com texto e URL. Uma seleção existente é
  usada como texto.
- **Ctrl+clique** num link abre-o no navegador do sistema; ao passar o mouse
  por cima, o URL aparece numa dica junto ao cursor e na barra de estado.
- Um link para `#nome`, ou para `outro.md#nome`, leva à **âncora** com esse nome
  (`<a id="nome"></a>`) ou ao título. As âncoras aparecem como uma pequena marca e são
  guardadas tal como estão; ao passar o mouse por cima, lê-se o seu nome.
- **Exibir → Seguir link** (Ctrl+Enter) abre o link em que está o cursor, também na vista de
  código, e **Exibir → Voltar** (Alt+←) leva de volta ao sítio de onde o seguiu, mesmo que
  seja outro documento.
- **Inserir → Imagem…** pede o texto alternativo e o caminho do arquivo (ou uma
  URL). Se o documento já estiver salvo, o caminho é escrito **relativo** ao
  `.md`, para que o documento continue portátil.
- **Colar uma imagem** da área de transferência (Ctrl+V, ou **Inserir → Colar
  imagem**) salva-a como PNG ao lado do `.md` e insere-a como
  `![alt](caminho-relativo)` em vez de incorporá-la: assim sobrevive ao
  round-trip para Markdown (as imagens incorporadas não).
- Arrastar um arquivo de imagem para a janela **não** a insere: como qualquer
  outro arquivo, ele é aberto em uma aba.

## Notas de rodapé

- **Inserir → Nota de rodapé** (Ctrl+Shift+N) insere uma referência numerada
  `[^n]` no cursor e cria a sua definição `[^n]:` no fim do documento, pronta para
  o texto da nota.
- As referências aparecem em **sobrescrito**; um **clique** numa delas leva o
  cursor à sua definição.
- São salvas como Markdown padrão (`texto[^1]` no corpo e, abaixo,
  `[^1]: a nota`), pelo que são compatíveis com outros editores.

## Destaques, símbolos e atalhos de texto

- **Inserir → Admoestação** cria um *callout* ao estilo do GitHub: uma citação cuja
  primeira linha é `[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` ou
  `[!CAUTION]`. Aparece com fundo colorido e título a cores, e é salvo como
  Markdown compatível com o GitHub.
- **Inserir → Régua horizontal** insere uma linha de separação (`---` em
  Markdown) entre blocos.
- **Inserir → Símbolos especiais…** abre um mapa de carateres por categorias
  (matemáticos, grego, setas, moeda, pontuação…); um clique insere o símbolo e a
  caixa fica aberta para inserir vários.
- **Atalhos `:nome:`**: ao escrever um código como `:alpha:` ou `:euro:`, é
  expandido para o símbolo correspondente (α, €…).
- **Inserir → Data** e **Data e hora** inserem a data (e hora) atual em formato
  localizado.

## Snippets (fragmentos reutilizáveis)

Um **snippet** é um pedaço de Markdown que guarda com um nome para o inserir depois
com um par de cliques: uma assinatura, um modelo de tabela, um aviso que repete com
frequência…

- **Inserir → Snippet** abre a lista dos que tem; ao escolher um, o seu conteúdo é
  inserido onde está o cursor (funciona também na vista de código).
- **Inserir → Snippet → Gerenciar snippets…** abre uma caixa para criar, editar e apagar
  os seus snippets. Cada um tem um **nome** (o que vê no menu) e um **corpo** em
  Markdown.
- São salvos nas configurações da aplicação, pelo que estão disponíveis em todos os
  seus documentos, não só no atual.

## Tabelas

- Com o cursor **dentro de uma tabela**, aparece por cima do editor uma **fila de botões** para inserir/eliminar linhas e colunas e alinhar a coluna.
- **Tab** passa à célula seguinte e **Shift+Tab** à anterior; **Tab** na última célula adiciona uma linha.
- **Inserir → Tabela…** pede linhas e colunas e cria a tabela onde está o
  cursor.
- **Inserir → Tabela da área de transferência** converte numa tabela os dados
  TSV/CSV (colunas separadas por tabulações, vírgulas ou ponto e vírgula) copiados de uma folha de
  cálculo ou de um arquivo CSV.
- As ações do menu **Tabela** (adicionar/remover linha ou coluna, alinhar coluna)
  só ficam ativas quando o cursor está dentro de uma tabela.
- O alinhamento da coluna (esquerda/centro/direita) é mantido ao salvar como
  `:--`/`:-:`/`--:`.
- **Tabela → Ordenar linhas por coluna** (ascendente/descendente) reordena as linhas
  pela coluna do cursor, mantendo o cabeçalho fixo; detecta se a coluna é numérica ou
  de texto.

## Fórmulas matemáticas

O md-editor suporta **fórmulas TeX** em linha (`$...$`) e em bloco (`$$...$$`),
com a sintaxe LaTeX habitual (Pandoc, Obsidian, Quarto…). Não é necessária
nenhuma dependência externa.

- **Inserir → Fórmula…** (Ctrl+Shift+F) abre uma caixa com um campo para o TeX e
  uma **pré-visualização ao vivo**: à medida que escreve vê o resultado. Escolha
  *Em linha* ou *Bloco* e confirme para inseri-la.
- As fórmulas são compostas em **2D real**: as frações (`\frac`) ficam empilhadas
  com uma barra, os grandes operadores (`\sum`, `\int`, `\prod`…) mostram os seus
  limites em cima e em baixo, as raízes (`\sqrt`) levam o seu vínculo, e há
  matrizes (`\begin{pmatrix}`…), coeficientes binomiais (`\binom`) e acentos
  (`\hat`, `\vec`, `\bar`…). As mais simples (potências, índices, grego) são
  compostas em linha. O desenho escala com o zoom.
- **Duplo clique** numa fórmula reabre a caixa com o seu TeX original
  pré-carregado: edita-se e, ao confirmar, é substituída.
- As fórmulas são **atómicas**: se escrever dentro, a aplicação lembra-lhe de usar
  o duplo clique; Backspace/Delete na borda apagam o grupo inteiro.
- Na **exportação** são mantidas: para LaTeX são emitidas tal como estão (com
  `amsmath` e `amssymb` no preâmbulo); para HTML/PDF/ODF são reduzidas à sua
  aproximação em linha.
- Na **vista de código** aparecem como `$...$` / `$$...$$`, com todos os carateres
  TeX (`\sum`, `\frac`, `_`, `*`) intactos ao salvar.

Exemplos:

```
A energia é $E = mc^2$.

$$
\sum_{i=1}^n a_i = \frac{n(n+1)}{2}
$$
```

> No código-fonte, `$$...$$` pode ocupar várias linhas (estilo Obsidian/Pandoc);
> `$...$` tem de abrir e fechar na mesma linha.

## Diagramas

Um bloco de código com a linguagem `mermaid` ou `plantuml` é **pré-visualizado
como imagem** logo abaixo do bloco, sem tocar no código (que continua editável)
nem no Markdown salvo.

- Requer a ferramenta correspondente instalada: **`plantuml`** (com Java) para
  PlantUML, ou **`mmdc`** (mermaid-cli, com Node) para Mermaid.
- Se a ferramenta faltar, abaixo do bloco aparece um aviso com o comando de
  instalação do seu sistema operacional; o bloco mantém-se como código.
- A imagem é apenas apresentação: não é escrita no Markdown nem conta como
  alteração não salva.
- **Exibir → Pré-visualizar diagramas** ativa ou desativa esta pré-visualização
  automática (ativada por padrão). Desative-a se preferir deixar os blocos como
  código — por exemplo quando você mesmo já insere uma imagem pré-renderizada
  abaixo do bloco e não quer vê-la em duplicado.

Por exemplo, um bloco de código etiquetado `mermaid` com `flowchart LR  A --> B
--> C` é pré-visualizado como o fluxograma correspondente.

## Verificação ortográfica

- Sublinha a vermelho as palavras mal escritas conforme o **idioma do documento**
  (obtido do front matter `lang`, da configuração de idioma ou do sistema). Não
  verifica o código, as fórmulas nem os links.
- O **clique direito** sobre uma palavra sublinhada oferece **sugestões** (um
  clique substitui-a), **Adicionar ao dicionário** (uma lista pessoal permanente) e
  **Ignorar** (durante a sessão).
- Ativa-se/desativa-se em **Exibir → Verificação ortográfica**, e o idioma define-se
  em **Exibir → Idioma da verificação** (ou deixa-se automático).
- Precisa de dicionários Hunspell: no Linux, os do sistema (`hunspell-es`,
  `hunspell-en-us`…); no Windows/macOS vêm com a aplicação.

## Localizar e substituir

- **Localizar** (Ctrl+F) abre uma barra inferior com campos para localizar e
  substituir, além de opções (maiúsculas/minúsculas, palavra inteira, regex).
  **Substituir…** (Ctrl+H) abre a mesma barra com o foco no campo de
  substituição. ESC fecha-a.
- **Localizar próxima** (F3) e **Localizar anterior** (Shift+F3) repetem a
  última busca sem voltar à barra, mesmo que esteja fechada; se você ainda não
  buscou nada, F3 abre a barra. A busca recomeça do início ao chegar ao fim.
- A barra realça **todas** as correspondências no documento e mostra um contador **«N de M»** (em que correspondência está, de quantas). **Substituir tudo** substitui-as todas de uma vez.
- Ao digitar, já se seleciona a primeira a partir do cursor, com uma cor diferente
  das demais; Enter passa à seguinte.

## Estrutura do documento

O painel lateral esquerdo mostra a estrutura de títulos (TOC): atualiza-se ao
escrever e, ao clicar numa entrada, o cursor salta para esse título.
Mostra-se/oculta-se com F9. Com **F6** move o foco do teclado para a
estrutura (mostrando-a se estiver oculta); aí, as teclas de seta percorrem os
títulos e **Enter** salta para o selecionado e devolve o foco ao editor. Premir
**F6** novamente devolve simplesmente o foco ao editor.

O **campo de filtro** no topo do painel mostra apenas os títulos que correspondem
ao que escreve (e os seus ascendentes); os botões **⊞/⊟** expandem ou recolhem
tudo. O recolhimento que define é **mantido** mesmo enquanto continua a editar.

Nos arquivos **JSON, XML, SVG, YAML, TOML e INI**, o painel mostra as suas chaves, secções ou
elementos: filtram-se e salta-se para eles da mesma forma, mas não se reordenam arrastando. Os
elementos de uma lista mostram a posição e o primeiro valor, para se distinguirem.

Pode **arrastar** uma entrada da estrutura para **reordenar** essa secção —o seu
título, o seu conteúdo e as suas subsecções— dentro do documento, sem mudar o
nível. Além disso, **Inserir → Índice (TOC)** insere no documento uma lista
aninhada dos títulos. **Exibir → Ir para o título…** (Ctrl+G) salta para um título
escrevendo parte do seu texto, e **Ir para a linha…** (Ctrl+L) leva o cursor para um número de linha (na vista de código, para a linha do Markdown). A **Paleta de comandos** (Ctrl+Shift+P) procura e executa qualquer ação dos menus escrevendo parte do seu nome.

## Estatísticas do documento

- **Exibir → Estatísticas do documento…** mostra palavras, caracteres (com e sem
  espaços), parágrafos, frases e tempo de leitura estimado (do documento ou da
  seleção).
- **Exibir → Mostrar contagem de palavras** ativa um contador permanente na barra de
  estado.
- **Exibir → Mostrar linha e coluna** mostra a posição do cursor (linha e coluna) na
  barra de estado.

## Modo sem distrações

**Exibir → Modo sem distrações** (F11) entra em tela cheia com o menu e as barras
ocultos e o texto centrado numa coluna de leitura. A estrutura, se visível, fica
encostada ao bloco central. ESC ou F11 saem.

## Modo foco

**Exibir → Modo de foco** (F12) ajuda-o a concentrar-se no que escreve sem sair da janela
normal. Um único interruptor ativa duas coisas ao mesmo tempo:

- **Máquina de escrever**: a linha do cursor mantém-se centrada na vertical. À
  medida que escreve, o texto desloca-se para que a linha ativa fique a meia altura,
  em vez de se ir colando à borda inferior.
- **Atenuação**: todo o documento se vê apagado exceto o parágrafo onde está o
  cursor, que se destaca nítido.

Funciona no editor visual e na vista de código, e é **independente** do modo sem
distrações (F11): pode usar os dois ao mesmo tempo ou cada um por sua conta.

## Vista de código

**Exibir → Código-fonte Markdown** (Ctrl+Shift+M) alterna entre o editor visual e um
editor de texto simples, em tela cheia, com o Markdown bruto. As alterações no
modo de código são aplicadas ao documento ao voltar ao modo visual.

**Exibir → Vista dividida** (Ctrl+Shift+D) mostra ambos ao mesmo tempo, lado a lado:
o editor visual e o código-fonte, sincronizados (o que escreve num reflete-se no
outro). É exclusiva com o modo de código em tela cheia.

Na vista de código há **comandos de linha** por teclado para a linha do cursor:
**Alt+↑ / Alt+↓** movem a linha para cima/baixo, **Ctrl+D** duplica-a,
**Ctrl+Shift+K** elimina-a e **Ctrl+J** une-a à seguinte.

**Exibir → Números de linha** numera as linhas no editor de código. De início está ativado
para dados, código e HTML, e desativado para Markdown e texto simples; a sua escolha é
lembrada separadamente para cada grupo. Os números não aparecem na vista visual nem no
modo sem distrações.

Ao escrever dados ou código, o editor ajuda: **Enter** mantém o recuo e aumenta-o depois de
`{`, `[` ou de uma chave YAML; **Tab** e **Shift+Tab** aumentam ou reduzem o recuo das linhas
selecionadas como o arquivo já faz (em YAML, sempre com espaços); parênteses, colchetes, chaves
e aspas fecham-se sozinhos e, quando o cursor toca num desses sinais (exceto as aspas), o seu
par é realçado. **Editar → Comentar ou descomentar linhas** (Ctrl+/) funciona em todos estes
formatos, exceto JSON, que não tem comentários.

**Editar → Formatar JSON ou XML** (Ctrl+Shift+I) coloca cada elemento na sua linha e **Compactar
JSON ou XML** remove os espaços desnecessários. O conteúdo não muda: em XML, o que mistura texto
e etiquetas fica como está, porque aí os espaços contam. Se o arquivo tiver um erro, o cursor
vai até ele e nada é alterado. Ambos funcionam também com SVG.

## Exportar e imprimir

**Arquivo → Exportar** oferece **PDF**, **HTML**, **ODF (.odt)**, **DOCX
(.docx)**, **LaTeX (.tex)**, **EPUB (.epub)** e **texto simples (.txt)**. Em ODF,
DOCX, LaTeX e EPUB é incorporado o idioma do documento (obtido do front matter
`lang`/`language`, da configuração da aplicação ou, em último caso, do idioma do
sistema). No PDF são incorporados o título e o autor quando constam do front
matter (`title`, `author`).

Também pode exportar **apenas a seleção para PDF** e usar a **Pré-visualização de
impressão**.

**Arquivo → Imprimir** (Ctrl+P) abre a caixa de diálogo do sistema; **Imprimir
seleção** imprime apenas o que está selecionado.

**Exibir → Números de página ao imprimir** (ativado por padrão) adiciona o número
de página no rodapé (`N / M`) ao imprimir e ao exportar para PDF.

## Temas e aparência

- **Editar → Preferências…** (Ctrl+,) reúne as configurações mais comuns (tema, luz quente, espaçamento entre linhas, realce da linha atual, modo de foco, números de página) numa janela com abas.
- **Exibir → Tema** oferece Claro, Escuro, GitHub Light, GitHub Dark, Monokai, Alto contraste, Solarized Light e Solarized Dark. **Seguir o sistema** ajusta o tema claro/escuro ao do sistema
  operacional.
- **Exibir → Tema → Luz quente noturna** atenua os azuis do fundo conforme a hora.
- **Exibir → Entrelinha** define a altura de linha do editor: Simples, 1,5 linhas ou Duplo.
- **Exibir → Realçar a linha atual** marca a linha do cursor com um fundo subtil.
- **Zoom**: Ctrl+roda do mouse, Ctrl++ / Ctrl+- e **Tamanho normal** (Ctrl+0)
  escalam toda a interface (não só o texto do editor).
- **Exibir → Idioma** muda o idioma da interface; aplica-se de imediato (a janela é
  recriada).

## Recuperação automática

Enquanto edita, o conteúdo é salvo automaticamente a cada poucos segundos numa
cópia de rascunho. Se a aplicação fechar de forma anómala, ao reabrir oferece
recuperar o que estava escrevendo.

## Acessibilidade

- **Leitores de tela**: o editor, o painel de esquema, os campos de pesquisa e os restantes controlos têm nome acessível; além disso, as mensagens de estado (salvo, «não encontrado», alterações no disco…) são anunciadas por voz.
- **Apenas com teclado**: todas as ações têm atalho ou entrada de menu (F10 ou Alt abre a barra de menus). Consulte a tabela [Atalhos](#atalhos).
- **Contraste e tamanho**: o tema **Alto contraste** e o **zoom** de toda a interface ajudam na baixa visão; o tamanho de letra inicial é o do sistema.
- **Foco**: o elemento focado é realçado com a cor de seleção do tema.

## Atalhos

| Ação                      | Atalho           |
|---------------------------|------------------|
| Novo                      | Ctrl+N           |
| Fechar aba                | Ctrl+W           |
| Reabrir aba fechada       | Ctrl+Shift+R     |
| Aba seguinte / anterior   | Ctrl+Page Down / Ctrl+Page Up (ou Ctrl+Tab / Ctrl+Shift+Tab) |
| Abrir                     | Ctrl+O           |
| Salvar                    | Ctrl+S           |
| Salvar como               | Ctrl+Shift+S     |
| Imprimir                  | Ctrl+P           |
| Preferências              | Ctrl+,           |
| Desfazer / Refazer        | Ctrl+Z / Ctrl+Y  |
| Negrito / Itálico         | Ctrl+B / Ctrl+I  |
| Sublinhado / Tachado      | Ctrl+U / Ctrl+Shift+X |
| Código em linha           | Ctrl+E           |
| Link                      | Ctrl+K           |
| Realçar (==marca==)       | Ctrl+Shift+H     |
| Sobrescrito / Subscrito   | Ctrl+Shift+E / Ctrl+Shift+- |
| Colar como texto simples  | Ctrl+Shift+V     |
| Colar como Markdown       | Ctrl+Alt+V       |
| Localizar / Substituir    | Ctrl+F / Ctrl+H  |
| Localizar próxima/anterior | F3 / Shift+F3  |
| Título H1 … H6            | Ctrl+1 … Ctrl+6  |
| Promover / rebaixar título | Ctrl+Shift+[ / Ctrl+Shift+] |
| Lista com marcadores / numerada / de tarefas | Ctrl+Shift+U / Ctrl+Shift+O / Ctrl+Shift+T |
| Aumentar / diminuir indentação | Ctrl+] / Ctrl+[ |
| Citação                   | Ctrl+Shift+Q     |
| Bloco de código           | Ctrl+Shift+K     |
| Inserir fórmula           | Ctrl+Shift+F     |
| Inserir nota de rodapé    | Ctrl+Shift+N     |
| Ir para título            | Ctrl+G           |
| Ir para a linha           | Ctrl+L           |
| Seguir link               | Ctrl+Enter       |
| Voltar após um link       | Alt+←            |
| Paleta de comandos        | Ctrl+Shift+P     |
| Focar estrutura / voltar ao editor | F6     |
| Vista de código Markdown  | Ctrl+Shift+M     |
| Vista dividida            | Ctrl+Shift+D     |
| Mover linha ↑ / ↓ (código) | Alt+↑ / Alt+↓   |
| Duplicar / eliminar / unir linha (código) | Ctrl+D / Ctrl+Shift+K / Ctrl+J |
| Comentar linhas (código) | Ctrl+/ |
| Formatar JSON ou XML | Ctrl+Shift+I |
| Estrutura                 | F9               |
| Sem distrações            | F11              |
| Modo de foco              | F12              |
| Zoom + / − / Normal       | Ctrl++ / Ctrl+− / Ctrl+0 |
| Ajuda                     | F1               |

> **Ctrl+Shift+K** faz duas coisas conforme onde você estiver: no editor visual
> aplica um **bloco de código**; na visualização do código **apaga a linha**. Não
> há conflito porque as ações de formatação ficam desativadas enquanto o painel
> de código tem o foco.
