# Manuale d'uso

**md-editor** è un editor visuale (WYSIWYG) di Markdown: scrivi e applichi la
formattazione sul testo già renderizzato, senza vedere il codice. Al salvataggio
il documento viene serializzato di nuovo in Markdown puro.

## Indice

- [Aprire e salvare](#aprire-e-salvare)
- [Formattare il testo](#formattare-il-testo)
- [Titoli, elenchi e blocchi](#titoli-elenchi-e-blocchi)
- [Trasformare il testo e gli appunti](#trasformare-il-testo-e-gli-appunti)
- [Collegamenti e immagini](#collegamenti-e-immagini)
- [Note a piè di pagina](#note-a-pie-di-pagina)
- [Riquadri, simboli e scorciatoie di testo](#riquadri-simboli-e-scorciatoie-di-testo)
- [Snippet (frammenti riutilizzabili)](#snippet-frammenti-riutilizzabili)
- [Tabelle](#tabelle)
- [Formule matematiche](#formule-matematiche)
- [Diagrammi](#diagrammi)
- [Controllo ortografico](#controllo-ortografico)
- [Trova e sostituisci](#trova-e-sostituisci)
- [Struttura del documento](#struttura-del-documento)
- [Statistiche del documento](#statistiche-del-documento)
- [Modalità senza distrazioni](#modalita-senza-distrazioni)
- [Modalità focus](#modalita-focus)
- [Vista del codice](#vista-del-codice)
- [Esportare e stampare](#esportare-e-stampare)
- [Temi e aspetto](#temi-e-aspetto)
- [Recupero automatico](#recupero-automatico)
- [Accessibilità](#accessibilita)
- [Scorciatoie](#scorciatoie)

## Aprire e salvare

- **File → Nuovo** (Ctrl+N) crea un documento vuoto in una nuova scheda.
- **File → Nuovo da modello** crea un documento a partire da uno scheletro pronto da
  compilare. I modelli sono raggruppati per categoria (Personale, Programmazione,
  Didattica, Azienda, Scrittura…).
- **Salva come modello…** salva il documento attuale come modello personale (con nome
  e categoria); riappare nel menu qui sopra insieme a quelli predefiniti. **Gestisci
  modelli…** (in fondo a quel menu) permette di modificarli o eliminarli.
- **File → Apri…** (Ctrl+O) apre un `.md` esistente. L'applicazione ricorda gli
  ultimi aperti in **File → Apri recenti**.
- **File → Importa** apre un documento da un altro formato convertendolo in Markdown
  in una nuova scheda senza titolo (l'originale non viene toccato): **Da HTML…** (una
  pagina web), **Da EPUB…** (un libro; i capitoli vengono letti in ordine) e **Altri
  formati (Pandoc)…** (DOCX, ODT, RTF, LaTeX, reStructuredText…, se Pandoc è installato).
  Funziona meglio con contenuti semplici; rispetta il set di caratteri dichiarato.
- **Salva** (Ctrl+S) e **Salva con nome…** (Ctrl+Maiusc+S) scrivono il documento in
  UTF-8. **Apri la cartella del documento** apre la cartella del documento nel gestore
  file.
- **Ripristina alla versione salvata** scarta le modifiche non salvate e ricarica
  il file dal disco (chiede conferma). Disponibile solo se il documento ha un file
  e modifiche in sospeso.
- Se il file cambia fuori dall'editor, l'applicazione lo rileva e, se non hai
  modifiche non salvate, lo ricarica; altrimenti chiede cosa fare.
- **Testo semplice**: i file `.txt` (UTF-8 o ASCII) si aprono in un editor di testo a
  larghezza fissa e vengono salvati **così come sono**, senza interpretare nulla come
  Markdown: si conservano gli spazi, le interruzioni di riga e il loro tipo (Windows o
  Unix). La formattazione, la struttura e le viste Markdown non sono disponibili. Per
  convertirne uno in Markdown, salvalo con l'estensione `.md`. **File → Nuovo testo
  semplice** ne crea uno da zero. I file con altre estensioni (codice, configurazione…) si
  aprono allo stesso modo, ma senza correttore ortografico.
  Se un vecchio `.txt` o `.md` non è in UTF-8, il programma lo spiega e propone di
  convertirlo mostrando prima il risultato; il file non cambia finché non lo salvi.
- **Pagine HTML**: i file `.html` e `.htm` si modificano come codice colorato, accanto a
  un'anteprima che si aggiorna mentre scrivi (**Visualizza → Vista divisa** la nasconde o la
  mostra). L'anteprima è semplificata: HTML e CSS di base, senza JavaScript né contenuti da
  Internet. **Apri nel browser** mostra la pagina vera, così com'è salvata. Esportando o
  stampando si ottiene la pagina, non il suo codice.
- **Dati e configurazione**: i file `.json`, `.xml` (anche `.xsd` e `.xsl`), `.dtd`, `.css`,
  `.yaml`, `.toml`, `.ini` e `.conf` si modificano come codice colorato e si salvano così come
  sono. In JSON e XML il primo errore viene segnalato mentre scrivi: è evidenziato nel testo e
  la barra di stato indica la riga e il motivo; fai clic per andarci.
- **Disegni SVG**: i file `.svg` si modificano come XML, accanto al disegno. L'anteprima è
  semplificata (senza animazioni né immagini di altri file); **Apri nel browser** lo mostra
  com'è davvero.
- Puoi anche **trascinare e rilasciare** un file sulla finestra per aprirlo.

### Schede (più documenti)

Puoi avere più documenti aperti contemporaneamente, ciascuno nella propria **scheda**:

- **Nuovo** (Ctrl+N), **Nuovo da modello** e **Apri** (Ctrl+O) creano una scheda (o
  riutilizzano la scheda vuota iniziale). Trascinare un file lo apre anch'esso in
  una scheda; se è già aperto, salta alla sua scheda.
- Cambia documento facendo clic sulla sua scheda; trascina le schede per
  riordinarle. Da tastiera, **Ctrl+PagGiù / Ctrl+PagSu** (o **Ctrl+Tab /
  Ctrl+Maiusc+Tab**) passano alla scheda successiva o precedente.
- **Chiudi scheda** (Ctrl+W) chiude quella corrente, chiedendo se ha modifiche non
  salvate. L'ultima scheda non si chiude: diventa un documento nuovo.
- **Riapri scheda chiusa** (Ctrl+Maiusc+R) riapre l'ultima scheda che hai chiuso
  (solo quelle che avevano un file su disco).
- L'etichetta mostra il nome del file e un punto (•) se ci sono modifiche non
  salvate.
- Il **clic destro** su una scheda offre **Apri la cartella del documento**, **Copia
  nome del file** e **Copia percorso completo**.
- Alla chiusura dell'applicazione i documenti aperti vengono ricordati e tutti
  riaperti al successivo avvio.

### *Front matter*

Se il documento inizia con un blocco `---…---` (YAML) o `+++…+++` (TOML), viene
conservato così com'è al salvataggio: non si vede nell'editor e non si modifica.
Serve per metadati come `title`, `lang`, ecc., usati in fase di esportazione.

## Formattare il testo

Seleziona un frammento e applica la formattazione con la barra degli strumenti o
il menu **Formato**:

- **Grassetto** (Ctrl+B), **Corsivo** (Ctrl+I), **Sottolineato** (Ctrl+U),
  **Barrato** (Ctrl+Maiusc+X).
- **Codice inline** (Ctrl+E) per frammenti a `spaziatura fissa`.
- **Collegamento** (Ctrl+K): aggiunge `[testo](url)` sulla selezione.
- **Evidenzia** (Ctrl+Maiusc+H): racchiude la selezione tra `==marca==`; il testo
  appare con uno sfondo di evidenziazione. Poiché `==` non è sintassi Markdown
  standard, viene salvato come testo letterale.
- **Apice** (Ctrl+Maiusc+E) e **Pedice** (Ctrl+Maiusc+-): alzano o abbassano il testo
  selezionato; salvati come `^testo^` e `~testo~` (stile Pandoc).

I pulsanti della barra riflettono la formattazione attiva sotto il cursore.

**Accoppiamento automatico.** Digitando `(`, `[`, `{` o `` ` `` la coppia si
chiude da sola e il cursore resta in mezzo; se c'è del testo selezionato, lo
avvolge. Se digiti il carattere di chiusura proprio davanti al suo compagno,
l'editor lo «salta» invece di duplicarlo.

**Regole di inserimento.** A inizio riga, digitare un marcatore Markdown di blocco
seguito da uno spazio trasforma la riga sul posto (senza lasciare il marcatore):
`#` … `######` + spazio → titolo H1…H6; `>` → citazione; `-`, `*` o `+` → elenco
puntato; `1.` (o `1)`) → elenco numerato. Produce lo stesso formato della barra.
Dentro un elenco, `[ ]` o `[x]` + spazio → casella di attività.

## Titoli, elenchi e blocchi

- **Titoli** H1–H6 da **Formato → H1** … **H6** o con Ctrl+1 … Ctrl+6.
  **Alza/abbassa** il titolo al cursore di un livello con
  Ctrl+Maiusc+[ / Ctrl+Maiusc+].
- **Elenchi**: puntati (Ctrl+Maiusc+U), numerati (Ctrl+Maiusc+O) e di attività
  (Ctrl+Maiusc+T, con casella). Premendo Invio alla
  fine di un punto si crea automaticamente il successivo; Invio su un punto vuoto
  esce dall'elenco. Un **clic sulla casella** di un'attività la spunta o la
  deseleziona.
- **Citazione** (Ctrl+Maiusc+Q, `>` all'inizio di un paragrafo) e **blocco di
  codice** (Ctrl+Maiusc+K) si
  applicano dalla barra; entrambi tornano correttamente a Markdown. Con
  **Formato → Linguaggio del blocco…** scegli il linguaggio di un blocco di
  codice (con il cursore al suo interno) per evidenziarne la sintassi.
- Passando il **mouse** su un blocco di codice, in alto a destra compaiono il suo **linguaggio** (clic per cambiarlo) e un pulsante per **copiare** il codice.
- **Rientro**: **Formato → Aumenta rientro** e **Riduci rientro** (Ctrl+] / Ctrl+[) annidano elenchi e citazioni.

## Trasformare il testo e gli appunti

- **Modifica → Trasforma testo** cambia il maiuscolo/minuscolo del testo:
  **MAIUSCOLE**, **minuscole** e **Iniziali maiuscole**. Agisce sulla selezione o, se non
  c'è selezione, sulla parola dov'è il cursore.
- **Modifica → Ordina righe** ordina alfabeticamente le righe selezionate. Qui la
  selezione serve davvero: senza di essa non fa nulla.
- **Tipografia intelligente** (nello stesso menu) converte nella selezione i
  trattini `--`/`---` in `–`/`—`, `...` in `…` e le virgolette dritte in
  tipografiche secondo il contesto.
- **Incolla come testo semplice** (Ctrl+Maiusc+V) incolla senza formattazione.
  **Incolla come Markdown** (Ctrl+Alt+V) converte il contenuto formattato degli
  appunti (HTML) in Markdown invece di incorporare la formattazione di origine.
- **Copia come HTML** copia la selezione (o il documento) come HTML, per
  incollarla in un'email, un CMS, ecc.
- **Copia come Markdown** copia la selezione (o il documento intero) come testo
  Markdown, per incollarla in un altro editor di Markdown o in un campo di codice.
- Quando incolli un **URL** su una selezione di testo, il testo viene collegato
  automaticamente.
- **Modifica → Pulisci il Markdown** normalizza l'intero documento in un'unica
  passata: uniforma i punti elenco a `-`, elimina gli spazi a fine riga, riduce
  le righe vuote in eccesso e regola lo spazio dopo i `#` dei titoli. È
  conservativo: non tocca l'interno dei blocchi di codice.

## Collegamenti e immagini

- **Inserisci → Collegamento…** apre una finestra con testo e URL. Una selezione
  esistente viene usata come testo.
- **Ctrl+clic** su un collegamento lo apre nel browser di sistema; passandoci
  sopra il mouse, l'URL appare in un suggerimento accanto al cursore e nella barra di stato.
- Un collegamento a `#nome`, o a `altro.md#nome`, porta all'**ancora** con quel nome
  (`<a id="nome"></a>`) o al titolo. Le ancore si vedono come un piccolo segno e si
  salvano così come sono; passandoci sopra il mouse se ne legge il nome.
- **Visualizza → Segui collegamento** (Ctrl+Invio) apre il collegamento in cui si trova il
  cursore, anche nella vista sorgente, e **Visualizza → Torna indietro** (Alt+←) riporta
  al punto da cui è stato seguito, anche in un altro documento.
- **Inserisci → Immagine…** chiede il testo alternativo e il percorso del file
  (o un URL). Se il documento è già salvato, il percorso viene scritto
  **relativo** al `.md`, così il documento resta portabile.
- **Incollare un'immagine** dagli appunti (Ctrl+V, o **Inserisci → Incolla
  immagine**) la salva come PNG accanto al `.md` e la inserisce come
  `![alt](percorso-relativo)` invece di incorporarla: così sopravvive al
  round-trip verso Markdown (le immagini incorporate no).
- Trascinare un file di immagine sulla finestra **non** la inserisce: come
  qualsiasi altro file, viene aperto in una scheda.

## Note a piè di pagina

- **Inserisci → Nota a piè di pagina** (Ctrl+Maiusc+N) inserisce un riferimento
  numerato `[^n]` al cursore e crea la sua definizione `[^n]:` in fondo al
  documento, pronta per il testo della nota.
- I riferimenti sono mostrati in **apice**; un **clic** su uno di essi sposta il
  cursore alla sua definizione.
- Vengono salvati come Markdown standard (`testo[^1]` nel corpo e, sotto,
  `[^1]: la nota`), quindi compatibili con altri editor.

## Riquadri, simboli e scorciatoie di testo

- **Inserisci → Riquadro** crea un *callout* in stile GitHub: una citazione la cui
  prima riga è `[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` o `[!CAUTION]`.
  Viene mostrato con sfondo colorato e titolo a colori, e salvato come Markdown
  compatibile con GitHub.
- **Inserisci → Linea orizzontale** inserisce una linea di separazione (`---` in
  Markdown) tra i blocchi.
- **Inserisci → Simboli speciali…** apre una mappa caratteri per categorie
  (matematici, greco, frecce, valute, punteggiatura…); un clic inserisce il
  simbolo e la finestra resta aperta per inserirne altri.
- **Scorciatoie `:nome:`**: digitando un codice come `:alpha:` o `:euro:` viene
  espanso al simbolo corrispondente (α, €…).
- **Inserisci → Data** e **Data e ora** inseriscono la data (e l'ora) attuale in
  formato localizzato.

## Snippet (frammenti riutilizzabili)

Uno **snippet** è un frammento di Markdown che salvi con un nome per inserirlo
poi con un paio di clic: una firma, un modello di tabella, un avviso che ripeti
spesso…

- **Inserisci → Snippet** apre l'elenco di quelli che hai; scegliendone uno, il
  suo contenuto viene inserito dove si trova il cursore (funziona anche nella
  vista del codice).
- **Inserisci → Snippet → Gestisci snippet…** apre una finestra per creare,
  modificare ed eliminare i tuoi snippet. Ognuno ha un **nome** (quello che vedi
  nel menu) e un **corpo** in Markdown.
- Vengono salvati nelle impostazioni dell'applicazione, quindi sono disponibili
  in tutti i tuoi documenti, non solo in quello corrente.

## Tabelle

- Con il cursore **dentro una tabella** compare sopra l'editor una **fila di pulsanti** per inserire/eliminare righe e colonne e allineare la colonna.
- **Tab** passa alla cella successiva e **Maiusc+Tab** alla precedente; **Tab** nell'ultima cella aggiunge una riga.
- **Inserisci → Tabella…** chiede righe e colonne e crea la tabella dov'è il
  cursore.
- **Inserisci → Tabella dagli appunti** converte in una tabella i dati TSV/CSV
  (colonne separate da tabulazioni, virgole o punti e virgola) copiati da un foglio di calcolo o da
  un file CSV.
- Le azioni del menu **Tabella** (aggiungi/rimuovi riga o colonna, allinea
  colonna) sono attive solo quando il cursore è dentro una tabella.
- L'allineamento della colonna (sinistra/centro/destra) viene conservato al
  salvataggio come `:--`/`:-:`/`--:`.
- **Tabella → Ordina le righe per colonna** (crescente/decrescente) riordina le
  righe in base alla colonna del cursore, mantenendo fissa l'intestazione; rileva se
  la colonna è numerica o testuale.

## Formule matematiche

md-editor supporta le **formule TeX** in linea (`$...$`) e a blocco (`$$...$$`),
con la consueta sintassi LaTeX (Pandoc, Obsidian, Quarto…). Non serve alcuna
dipendenza esterna.

- **Inserisci → Formula…** (Ctrl+Maiusc+F) apre una finestra con un campo per il
  TeX e un'**anteprima dal vivo**: mentre scrivi vedi il risultato. Scegli *In
  linea* o *A blocco* e conferma per inserirla.
- Le formule sono impaginate in **2D reale**: le frazioni (`\frac`) sono
  impilate con una barra, i grandi operatori (`\sum`, `\int`, `\prod`…) mostrano
  i limiti sopra e sotto, le radici (`\sqrt`) hanno il loro vinculum, e ci sono
  matrici (`\begin{pmatrix}`…), coefficienti binomiali (`\binom`) e accenti
  (`\hat`, `\vec`, `\bar`…). Le più semplici (potenze, pedici, greco) sono
  composte in linea. Il rendering scala con lo zoom.
- **Doppio clic** su una formula riapre la finestra con il suo TeX originale
  precaricato: la modifichi e alla conferma viene sostituita.
- Le formule sono **atomiche**: se digiti all'interno, l'app ricorda di usare il
  doppio clic; Backspace/Canc al bordo eliminano l'intero gruppo.
- All'**esportazione** vengono conservate: in LaTeX vengono emesse così come sono
  (con `amsmath` e `amssymb` nel preambolo); in HTML/PDF/ODF vengono ridotte alla
  loro approssimazione in linea.
- Nella **vista del codice** appaiono come `$...$` / `$$...$$`, con tutti i
  caratteri TeX (`\sum`, `\frac`, `_`, `*`) intatti al salvataggio.

Esempi:

```
L'energia è $E = mc^2$.

$$
\sum_{i=1}^n a_i = \frac{n(n+1)}{2}
$$
```

> Nel sorgente, `$$...$$` può estendersi su più righe (stile Obsidian/Pandoc);
> `$...$` deve aprirsi e chiudersi sulla stessa riga.

## Diagrammi

Un blocco di codice con linguaggio `mermaid` o `plantuml` viene **mostrato in
anteprima come immagine** subito sotto il blocco, senza toccare il codice (che
resta modificabile) né il Markdown salvato.

- Richiede lo strumento corrispondente installato: **`plantuml`** (con Java) per
  PlantUML, o **`mmdc`** (mermaid-cli, con Node) per Mermaid.
- Se lo strumento manca, sotto il blocco appare un avviso con il comando di
  installazione per il tuo sistema operativo; il blocco resta come codice.
- L'immagine è solo presentazione: non viene scritta nel Markdown e non conta come
  modifica non salvata.
- **Visualizza → Anteprima dei diagrammi** attiva o disattiva questa anteprima
  automatica (attiva per impostazione predefinita). Disattivala se preferisci
  lasciare i blocchi come codice — per esempio quando inserisci già tu
  un'immagine pre-renderizzata sotto il blocco e non vuoi vederla doppia.

Ad esempio, un blocco di codice etichettato `mermaid` contenente `flowchart LR  A
--> B --> C` viene mostrato come il diagramma di flusso corrispondente.

## Controllo ortografico

- Sottolinea in rosso le parole errate secondo la **lingua del documento** (presa
  dal front matter `lang`, dall'impostazione di lingua o dal sistema). Non
  controlla il codice, le formule né i collegamenti.
- Il **clic destro** su una parola sottolineata offre **suggerimenti** (un clic la
  sostituisce), **Aggiungi al dizionario** (un elenco personale permanente) e
  **Ignora** (per la sessione).
- Si attiva/disattiva in **Visualizza → Controllo ortografico**, e la lingua si
  imposta in **Visualizza → Lingua del controllo ortografico** (o si lascia
  automatica).
- Servono dizionari Hunspell: su Linux quelli di sistema (`hunspell-es`,
  `hunspell-en-us`…); su Windows/macOS sono forniti con l'applicazione.

## Trova e sostituisci

- **Trova** (Ctrl+F) apre una barra in basso con campi per trovare e sostituire,
  oltre alle opzioni (maiuscole/minuscole, parola intera, regex).
  **Sostituisci…** (Ctrl+H) apre la stessa barra con il fuoco nel campo di
  sostituzione. ESC la chiude.
- **Trova successivo** (F3) e **Trova precedente** (Maiusc+F3) ripetono l'ultima
  ricerca senza tornare alla barra, anche se è chiusa; se non hai ancora cercato
  nulla, F3 apre la barra. La ricerca riparte da capo alla fine del documento.
- La barra evidenzia **tutte** le corrispondenze nel documento e mostra un contatore **«N di M»** (su quale corrispondenza sei, sul totale). **Sostituisci tutto** le sostituisce tutte in una volta.
- Già mentre scrivi viene selezionata la prima corrispondenza a partire dal cursore,
  con un colore diverso dalle altre; Invio passa alla successiva.

## Struttura del documento

Il pannello laterale sinistro mostra la struttura dei titoli (TOC): si aggiorna
mentre scrivi e, facendo clic su una voce, il cursore salta a quel titolo. Si
mostra/nasconde con F9. Con **F6** sposti il fuoco della tastiera
sulla struttura (mostrandola se è nascosta); lì i tasti freccia scorrono tra i
titoli e **Invio** salta a quello selezionato riportando il fuoco all'editor.
Premendo di nuovo **F6** il fuoco torna semplicemente all'editor.

Il **campo di filtro** in alto nel pannello mostra solo i titoli che corrispondono
a ciò che digiti (e i loro antenati); i pulsanti **⊞/⊟** espandono o comprimono
tutto. La compressione che imposti si **conserva** anche mentre continui a modificare.

Nei file **JSON, XML, SVG, YAML, TOML e INI** il pannello mostra chiavi, sezioni o elementi: si
filtrano e si raggiungono allo stesso modo, ma non si riordinano trascinandoli. Gli elementi di
un elenco riportano la posizione e il primo valore, per distinguerli.

Puoi **trascinare** una voce della struttura per **riordinare** quella sezione —il
suo titolo, il suo contenuto e le sue sottosezioni— nel documento, senza cambiare
il livello. Inoltre, **Inserisci → Indice (TOC)** inserisce nel documento un
elenco annidato dei titoli. **Visualizza → Vai all'intestazione…** (Ctrl+G) salta a un
titolo digitando parte del suo testo, e **Vai alla riga…** (Ctrl+L) porta il
cursore a un numero di riga (nella vista sorgente, alla riga del Markdown). La
**Palette dei comandi** (Ctrl+Maiusc+P) trova ed esegue qualsiasi azione dei
menu digitando parte del suo nome.

## Statistiche del documento

- **Visualizza → Statistiche del documento…** mostra parole, caratteri (con e
  senza spazi), paragrafi, frasi e tempo di lettura stimato (del documento o
  della selezione).
- **Visualizza → Mostra conteggio parole** attiva un contatore permanente nella
  barra di stato.
- **Visualizza → Mostra riga e colonna** mostra la posizione del cursore (riga e
  colonna) nella barra di stato.

## Modalità senza distrazioni

**Visualizza → Modalità senza distrazioni** (F11) passa a schermo intero con menu e barre
nascosti e il testo centrato in una colonna di lettura. La struttura, se visibile,
resta accostata al blocco centrale. ESC o F11 escono.

## Modalità focus

**Visualizza → Modalità focus** (F12) ti aiuta a concentrarti su ciò che scrivi senza
uscire dalla finestra normale. Un unico interruttore attiva due cose insieme:

- **Macchina da scrivere**: la riga del cursore resta centrata in verticale.
  Mentre scrivi, il testo scorre in modo che la riga attiva rimanga a metà
  altezza, invece di accostarsi via via al bordo inferiore.
- **Attenuazione**: tutto il documento appare smorzato tranne il paragrafo in
  cui si trova il cursore, che spicca nitido.

Funziona nell'editor visuale e nella vista del codice, ed è **indipendente**
dalla modalità senza distrazioni (F11): puoi usarle entrambe insieme o ciascuna
per conto suo.

## Vista del codice

**Visualizza → Sorgente Markdown** (Ctrl+Maiusc+M) alterna tra l'editor visuale e
un editor di testo semplice, a schermo intero, con il Markdown grezzo. Le
modifiche in modalità sorgente vengono riportate nel documento al ritorno alla
modalità visuale.

**Visualizza → Vista divisa** (Ctrl+Maiusc+D) mostra entrambi insieme, fianco a
fianco: l'editor visuale e il sorgente, sincronizzati (ciò che digiti in uno si
riflette nell'altro). È esclusiva con la modalità sorgente a schermo intero.

Nella vista sorgente ci sono **comandi di riga** da tastiera sulla riga del cursore:
**Alt+↑ / Alt+↓** spostano la riga su/giù, **Ctrl+D** la duplica, **Ctrl+Maiusc+K**
la elimina e **Ctrl+J** la unisce alla successiva.

**Visualizza → Numeri di riga** numera le righe nell'editor di codice. All'inizio è attivo
per dati, codice e HTML e disattivato per Markdown e testo semplice; la tua scelta viene
ricordata separatamente per ciascun gruppo. I numeri non compaiono nella vista visuale né
nella modalità senza distrazioni.

Quando scrivi dati o codice, l'editor ti aiuta: **Invio** mantiene il rientro e lo aumenta
dopo `{`, `[` o una chiave YAML; **Tab** e **Maiusc+Tab** aumentano o riducono il rientro delle
righe selezionate come fa già il file (sempre con spazi in YAML); parentesi e virgolette si
chiudono da sole e, quando il cursore tocca una parentesi, viene evidenziata la sua compagna.
**Modifica → Commenta o decommenta le righe** (Ctrl+/) vale per tutti questi formati tranne
JSON, che non ha commenti.

**Modifica → Formatta JSON o XML** (Ctrl+Maiusc+I) mette ogni elemento su una riga propria e
**Compatta JSON o XML** toglie gli spazi superflui. Il contenuto non cambia: in XML ciò che
mescola testo e tag resta com'è, perché lì gli spazi contano. Se il file contiene un errore, il
cursore ci va e non viene modificato nulla. Valgono anche per gli SVG.

## Esportare e stampare

**File → Esporta** offre **PDF**, **HTML**, **ODF (.odt)**, **DOCX (.docx)**,
**LaTeX (.tex)**, **EPUB (.epub)** e **testo semplice (.txt)**. In ODF, DOCX, LaTeX
ed EPUB viene incorporata la lingua del documento (presa dal front matter
`lang`/`language`, dall'impostazione dell'applicazione o, in ultima istanza, dalla
lingua del sistema). In PDF vengono incorporati il titolo e l'autore quando sono
presenti nel front matter (`title`, `author`).

Puoi anche esportare **solo la selezione in PDF** e usare l'**Anteprima di
stampa**.

**File → Stampa** (Ctrl+P) apre la finestra di sistema; **Stampa selezione** stampa
solo ciò che è selezionato.

**Visualizza → Numeri di pagina in stampa** (attivo per impostazione predefinita)
aggiunge il numero di pagina nel piè di pagina (`N / M`) in stampa e nell'esportazione PDF.

## Temi e aspetto

- **Modifica → Preferenze…** (Ctrl+,) raccoglie le impostazioni più comuni (tema, luce calda, interlinea, evidenziazione della riga corrente, modalità focus, numeri di pagina) in una finestra a schede.
- **Visualizza → Tema** offre Chiaro, Scuro, GitHub Light, GitHub Dark, Monokai, Contrasto elevato, Solarized Light e Solarized Dark. **Segui il sistema** allinea il tema chiaro/scuro a quello del
  sistema operativo.
- **Visualizza → Tema → Luce calda notturna** attenua i blu dello sfondo in base all'ora.
- **Visualizza → Interlinea** imposta l'altezza di riga dell'editor: Singola, 1,5 righe o Doppia.
- **Visualizza → Evidenzia la riga corrente** segna la riga del cursore con uno sfondo tenue.
- **Zoom**: Ctrl+rotellina, Ctrl++ / Ctrl+- e **Dimensione normale** (Ctrl+0)
  scalano tutta l'interfaccia (non solo il testo dell'editor).
- **Visualizza → Lingua** cambia la lingua dell'interfaccia; si applica all'istante
  (la finestra viene ricreata).

## Recupero automatico

Mentre modifichi, il contenuto viene salvato automaticamente ogni pochi secondi in
una copia di bozza. Se l'applicazione si chiude in modo anomalo, alla riapertura
propone di recuperare ciò che stavi scrivendo.

## Accessibilità

- **Lettori di schermo**: l’editor, il pannello della struttura, i campi di ricerca e gli altri controlli hanno un nome accessibile; inoltre i messaggi di stato (salvato, «non trovato», modifiche su disco…) vengono annunciati a voce.
- **Solo da tastiera**: ogni azione ha una scorciatoia o una voce di menu (F10 o Alt apre la barra dei menu). Vedi la tabella [Scorciatoie](#scorciatoie).
- **Contrasto e dimensione**: il tema **Contrasto elevato** e lo **zoom** dell’intera interfaccia aiutano in caso di ipovisione; la dimensione iniziale del carattere è quella di sistema.
- **Fuoco**: l’elemento con il fuoco viene evidenziato con il colore di selezione del tema.

## Scorciatoie

| Azione                    | Scorciatoia      |
|---------------------------|------------------|
| Nuovo                     | Ctrl+N           |
| Chiudi scheda             | Ctrl+W           |
| Riapri scheda chiusa      | Ctrl+Maiusc+R    |
| Scheda successiva / precedente | Ctrl+PagGiù / Ctrl+PagSu (o Ctrl+Tab / Ctrl+Maiusc+Tab) |
| Apri                      | Ctrl+O           |
| Salva                     | Ctrl+S           |
| Salva con nome            | Ctrl+Maiusc+S    |
| Stampa                    | Ctrl+P           |
| Preferenze                | Ctrl+,           |
| Annulla / Ripeti          | Ctrl+Z / Ctrl+Y  |
| Grassetto / Corsivo       | Ctrl+B / Ctrl+I  |
| Sottolineato / Barrato    | Ctrl+U / Ctrl+Maiusc+X |
| Codice inline             | Ctrl+E           |
| Collegamento              | Ctrl+K           |
| Evidenzia (==marca==)     | Ctrl+Maiusc+H    |
| Apice / Pedice            | Ctrl+Maiusc+E / Ctrl+Maiusc+- |
| Incolla come testo semplice | Ctrl+Maiusc+V  |
| Incolla come Markdown     | Ctrl+Alt+V       |
| Trova / Sostituisci       | Ctrl+F / Ctrl+H  |
| Trova successivo/precedente | F3 / Maiusc+F3 |
| Titolo H1 … H6            | Ctrl+1 … Ctrl+6  |
| Alza / abbassa titolo     | Ctrl+Maiusc+[ / Ctrl+Maiusc+] |
| Elenco puntato / numerato / attività | Ctrl+Maiusc+U / Ctrl+Maiusc+O / Ctrl+Maiusc+T |
| Aumenta / riduci rientro  | Ctrl+] / Ctrl+[  |
| Citazione                 | Ctrl+Maiusc+Q    |
| Blocco di codice          | Ctrl+Maiusc+K    |
| Inserisci formula         | Ctrl+Maiusc+F    |
| Inserisci nota            | Ctrl+Maiusc+N    |
| Vai al titolo             | Ctrl+G           |
| Vai alla riga             | Ctrl+L           |
| Segui collegamento        | Ctrl+Invio       |
| Torna indietro            | Alt+←            |
| Palette dei comandi       | Ctrl+Maiusc+P    |
| Struttura (fuoco) / editor | F6    |
| Vista sorgente Markdown   | Ctrl+Maiusc+M    |
| Vista divisa              | Ctrl+Maiusc+D    |
| Sposta riga ↑ / ↓ (sorgente) | Alt+↑ / Alt+↓ |
| Duplica / elimina / unisci riga (sorgente) | Ctrl+D / Ctrl+Maiusc+K / Ctrl+J |
| Commenta le righe (codice) | Ctrl+/ |
| Formatta JSON o XML | Ctrl+Maiusc+I |
| Struttura                 | F9               |
| Senza distrazioni         | F11              |
| Modalità focus            | F12              |
| Zoom + / − / Normale      | Ctrl++ / Ctrl+− / Ctrl+0 |
| Aiuto                     | F1               |

> **Ctrl+Maiusc+K** fa due cose a seconda di dove sei: nell'editor visuale
> applica un **blocco di codice**; nella vista del codice **cancella la riga**.
> Non vanno in conflitto perché le azioni di formattazione sono disattivate
> mentre il pannello del codice ha il fuoco.
