# User manual

**md-editor** is a visual (WYSIWYG) Markdown editor: you write and format on the
already-rendered text, without seeing the code. On save, the document is
serialized back to plain Markdown.

## Index

- [Opening and saving](#opening-and-saving)
- [Formatting text](#formatting-text)
- [Headings, lists and blocks](#headings-lists-and-blocks)
- [Transforming text and the clipboard](#transforming-text-and-the-clipboard)
- [Links and images](#links-and-images)
- [Footnotes](#footnotes)
- [Admonitions, symbols and text shortcuts](#admonitions-symbols-and-text-shortcuts)
- [Snippets (reusable fragments)](#snippets-reusable-fragments)
- [Tables](#tables)
- [Math formulas](#math-formulas)
- [Diagrams](#diagrams)
- [Spell checking](#spell-checking)
- [Find and replace](#find-and-replace)
- [Document outline](#document-outline)
- [Document statistics](#document-statistics)
- [Distraction-free mode](#distraction-free-mode)
- [Focus mode](#focus-mode)
- [Source view](#source-view)
- [Export and print](#export-and-print)
- [Themes and appearance](#themes-and-appearance)
- [Automatic recovery](#automatic-recovery)
- [Accessibility](#accessibility)
- [Shortcuts](#shortcuts)

## Opening and saving

- **File → New** (Ctrl+N) creates an empty document in a new tab.
- **File → New from template** creates a document from a skeleton ready to fill in.
  Templates are grouped by category (Personal, Programming, Teaching, Business,
  Writing…).
- **Save as template…** saves the current document as your own template (with a name
  and category); it reappears in the menu above alongside the built-in ones. **Manage
  templates…** (at the bottom of that menu) lets you edit or delete them.
- **File → Open…** (Ctrl+O) opens an existing `.md`. The application remembers
  the most recent ones in **File → Open Recent**.
- **File → Import** opens a document from another format, converting it to Markdown
  in a new untitled tab (the original is left untouched): **From HTML…** (a web page),
  **From EPUB…** (a book; its chapters are read in order) and **Other formats (Pandoc)…**
  (DOCX, ODT, RTF, LaTeX, reStructuredText…, if Pandoc is installed). Works best with
  simple content; it respects the declared character set.
- **Save** (Ctrl+S) and **Save As…** (Ctrl+Shift+S) write the document in UTF-8.
  **Open containing folder** opens the document's folder in the file manager.
- **Revert to saved** discards unsaved changes and reloads the file from disk
  (asks for confirmation). Available only when the document has a file and
  pending changes.
- If the file changes outside the editor, the application detects it and, if you
  have no unsaved changes, reloads it; if you do, it asks what to do.
- **Plain text**: `.txt` files (UTF-8 or ASCII) open in a fixed-width text editor and are
  saved **as they are**, without interpreting anything as Markdown: spaces, line breaks and
  their type (Windows or Unix) are kept. Formatting, the outline and the Markdown views are
  not available in them. To turn one into Markdown, save it with the `.md` extension.
  **File → New plain text** creates one from scratch. Files with other extensions (code,
  configuration…) open the same way, but without spell checking.
  If an old `.txt` or `.md` file is not in UTF-8, the program explains it and offers to
  convert it, showing you the result first; the file does not change until you save it.
- **HTML pages**: `.html` and `.htm` files are edited as code, with colours, next to a
  preview that updates as you type (**View → Split view** hides or shows it). The preview is
  simplified: basic HTML and CSS, without JavaScript or Internet content. **Open in
  browser** shows the real page, as it is saved. Exporting or printing outputs the page, not
  its code.
- **Data and configuration**: `.json`, `.xml` (also `.xsd` and `.xsl`), `.dtd`, `.css`,
  `.yaml`, `.toml`, `.ini` and `.conf` files are edited as code, with colours, and saved as
  they are. In JSON and XML the first error is reported as you type: it is marked in the text
  and the status bar gives the line and the reason; click it to go there.
- **SVG drawings**: `.svg` files are edited as XML, next to the drawing. The preview is
  simplified (no animations or images from other files); **Open in browser** shows it as it
  really is.
- You can also **drag and drop** a file onto the window to open it.

### Tabs (multiple documents)

You can have several documents open at once, each in its own **tab**:

- **New** (Ctrl+N), **New from template** and **Open** (Ctrl+O) create a tab (or
  reuse the empty initial tab). Dropping a file also opens it in a tab; if it is
  already open, it jumps to its tab.
- Switch documents by clicking their tab; drag tabs to reorder them. With the
  keyboard, **Ctrl+PageDown / Ctrl+PageUp** (or **Ctrl+Tab / Ctrl+Shift+Tab**)
  jump to the next or previous tab.
- **Close tab** (Ctrl+W) closes the current one, asking whether it has unsaved
  changes. The last tab is not closed: it becomes a new document.
- **Reopen closed tab** (Ctrl+Shift+R) reopens the last tab you closed (only
  those that had a file on disk).
- The label shows the file name and a dot (•) when there are unsaved changes.
- **Right-clicking** a tab offers **Open containing folder**, **Copy file name**
  and **Copy full path**.
- On closing the application the open documents are remembered and all reopened
  the next time you start.

### *Front matter*

If the document starts with a `---…---` (YAML) or `+++…+++` (TOML) block, it is
preserved verbatim on save: it is not shown in the editor and not edited. It is
used for metadata such as `title`, `lang`, etc., which are used when exporting.

## Formatting text

Select a fragment and apply formatting with the toolbar or the **Format** menu:

- **Bold** (Ctrl+B), **Italic** (Ctrl+I), **Underline** (Ctrl+U),
  **Strikethrough** (Ctrl+Shift+X).
- **Inline code** (Ctrl+E) for `monospaced` fragments.
- **Link** (Ctrl+K): adds `[text](url)` over the selection.
- **Highlight** (Ctrl+Shift+H): wraps the selection in `==mark==`; the text is shown
  with a highlight background. Since `==` isn't standard Markdown syntax, it's saved
  as literal text.
- **Superscript** (Ctrl+Shift+E) and **Subscript** (Ctrl+Shift+-): raise or lower the
  selected text; saved as `^text^` and `~text~` (Pandoc style).

The toolbar buttons reflect the active formatting under the cursor.

**Auto-pairing.** When you type `(`, `[`, `{` or `` ` `` the pair is closed
automatically and the cursor stays in the middle; if there is a selection, it is
wrapped. If you type the closing character right in front of its match, the
editor "skips over" it instead of duplicating it.

**Input rules.** At the start of a line, typing a Markdown block marker followed by a
space transforms the line in place (without leaving the marker): `#` … `######` +
space → heading H1…H6; `>` → quote; `-`, `*` or `+` → bullet list; `1.` (or `1)`) →
numbered list. Produces the same format as the toolbar.
Inside a list, `[ ]` or `[x]` + space → task checkbox.

## Headings, lists and blocks

- **Headings** H1–H6 from **Format → H1** … **H6** or with Ctrl+1 … Ctrl+6.
  **Promote/demote** the heading at the cursor by one level with
  Ctrl+Shift+[ / Ctrl+Shift+].
- **Lists**: bullets (Ctrl+Shift+U), numbered (Ctrl+Shift+O) and task lists
  (Ctrl+Shift+T, with a checkbox). Pressing Enter
  at the end of an item automatically creates the next one; Enter on an empty
  item leaves the list. A **click on the checkbox** of a task toggles it.
- **Quote** (Ctrl+Shift+Q, `>` at the start of a paragraph) and **code block**
  (Ctrl+Shift+K) are applied
  from the toolbar; both round-trip to Markdown correctly. With **Format → Block
  language…** you choose the language of a code block (with the cursor inside it)
  so its syntax gets highlighted.
- When you **hover** over a code block, its **language** (click to change it) and a **copy** button appear in the top-right corner.
- **Indentation**: **Format → Increase indent** and **Decrease indent** (Ctrl+] / Ctrl+[) nest
  lists and quotes.

## Transforming text and the clipboard

- **Edit → Transform text** changes the case of the text: **UPPERCASE**,
  **lowercase** and **Capitalize Words**. It acts on the selection or, if there is no
  selection, on the word under the cursor.
- **Edit → Sort lines** sorts the selected lines alphabetically. This one does
  need a selection: without one it does nothing.
- **Smart typography** (in the same menu) converts the dashes `--`/`---` in the
  selection to `–`/`—`, `...` to `…` and straight quotes to typographic ones
  according to context.
- **Paste as plain text** (Ctrl+Shift+V) pastes without formatting. **Paste as
  Markdown** (Ctrl+Alt+V) converts the clipboard's rich content (HTML) to
  Markdown instead of embedding the source's formatting.
- **Copy as HTML** copies the selection (or the document) as HTML, to paste into
  email, a CMS, etc.
- **Copy as Markdown** copies the selection (or the whole document) as Markdown
  text, to paste into another Markdown editor or a code field.
- When you paste a **URL** over a text selection, the text is linked
  automatically.
- **Edit → Clean up Markdown** normalizes the whole document in one pass: it
  unifies bullets to `-`, trims trailing spaces at the end of each line,
  collapses extra blank lines and fixes the spacing after the `#` of headings.
  It is conservative: it does not touch the inside of code blocks.

## Links and images

- **Insert → Link…** opens a dialog with text and URL. If you had a selection,
  it is used as the text.
- **Ctrl+click** on a link opens it in the system browser; hovering over it
  shows the URL in a tooltip next to the cursor and in the status bar.
- A link to `#name`, or to `other.md#name`, goes to the **anchor** with that name
  (`<a id="name"></a>`) or to the heading. Anchors are shown as a small mark and
  saved exactly as they are; hover over one to read its name.
- **View → Follow link** (Ctrl+Enter) opens the link at the cursor, also in the source
  view, and **View → Go back** (Alt+←) returns you to where you followed it from, even
  if that is another document.
- **Insert → Image…** asks for the alternative text and the file path (or a
  URL). If the document is already saved, the path is written **relative** to the
  `.md`, so the document stays portable.
- **Pasting an image** from the clipboard (Ctrl+V, or **Insert → Paste image**)
  saves it as PNG next to the `.md` and inserts it as `![alt](relative-path)`
  instead of embedding it: this way it survives the round-trip to Markdown
  (embedded images do not).
- Dragging an image file onto the window does **not** insert it: like any other
  file, it is opened in a tab.

## Footnotes

- **Insert → Footnote** (Ctrl+Shift+N) inserts a numbered reference `[^n]` at the
  cursor and creates its definition `[^n]:` at the end of the document, ready for
  you to write the note text.
- References are shown as **superscript**; **clicking** one jumps the cursor to
  its definition.
- They are saved as standard Markdown (`text[^1]` in the body and, below,
  `[^1]: the note`), so they are compatible with other editors.

## Admonitions, symbols and text shortcuts

- **Insert → Admonition** creates a GitHub-style callout: a quote whose first
  line is `[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` or `[!CAUTION]`. It
  is shown with a tinted background and a colored title, and is saved as
  GitHub-compatible Markdown.
- **Insert → Horizontal rule** inserts a separator line (`---` in Markdown)
  between blocks.
- **Insert → Special symbols…** opens a character map by categories
  (mathematical, Greek, arrows, currency, punctuation…); a click inserts the
  symbol and the dialog stays open to insert several.
- **`:name:` shortcuts**: typing a code such as `:alpha:` or `:euro:` expands to
  the corresponding symbol (α, €…).
- **Insert → Date** and **Date and time** insert the current date (and time) in
  localized format.

## Snippets (reusable fragments)

A **snippet** is a piece of Markdown that you save under a name to insert it
later with a couple of clicks: a signature, a table template, a notice you often
repeat…

- **Insert → Snippet** unfolds the list of the ones you have; when you choose
  one, its content is inserted where the cursor is (it also works in the source
  view).
- **Insert → Snippet → Manage snippets…** opens a dialog to create, edit and
  delete your snippets. Each one has a **name** (the one you see in the menu) and
  a **body** in Markdown.
- They are saved in the application settings, so they are available in all your
  documents, not just the current one.

## Tables

- When the cursor is **inside a table**, a **row of buttons** appears above the editor to insert/delete rows and columns and align the column.
- **Tab** moves to the next cell and **Shift+Tab** to the previous one; **Tab** in the last cell adds a row.
- **Insert → Table…** asks for rows and columns and creates the table where the
  cursor is.
- **Insert → Table from clipboard** turns TSV/CSV data (columns separated by tabs,
  commas or semicolons) copied from a spreadsheet or a CSV file into a table.
- The **Table** menu actions (add/remove row or column, align column) are only
  enabled when the cursor is inside a table.
- Column alignment (left/center/right) is preserved on save as `:--`/`:-:`/`--:`.
- **Table → Sort rows by column** (ascending/descending) reorders the rows by the
  cursor's column, keeping the header fixed; it detects whether the column is
  numeric or text.

## Math formulas

md-editor supports **TeX formulas** inline (`$...$`) and in block (`$$...$$`),
with the usual LaTeX syntax (Pandoc, Obsidian, Quarto…). No external dependency
is needed.

- **Insert → Formula…** (Ctrl+Shift+F) opens a dialog with a field for the TeX
  and a **live preview**: as you type you see how it will look. Choose *Inline*
  or *Block* and accept to insert it.
- Formulas are laid out in **real 2D**: fractions (`\frac`) stack with a bar,
  large operators (`\sum`, `\int`, `\prod`…) show their limits above and below,
  roots (`\sqrt`) carry their vinculum, and there are matrices
  (`\begin{pmatrix}`…), binomials (`\binom`) and accents (`\hat`, `\vec`,
  `\bar`…). Simpler ones (powers, subscripts, Greek) are composed inline. The
  rendering scales with the zoom.
- **Double-click** on a formula reopens the dialog with its original TeX
  preloaded: you edit and on accept it is replaced.
- Formulas are **atomic**: if you type inside, the app reminds you to use the
  double-click; Backspace/Delete at their edge delete the whole group.
- When **exporting** they are preserved: to LaTeX they are emitted verbatim
  (with `amsmath` and `amssymb` in the preamble); to HTML/PDF/ODF they fall back
  to their inline approximation.
- In the **source view** they appear as `$...$` / `$$...$$`, with all the TeX
  characters (`\sum`, `\frac`, `_`, `*`) intact on save.

Examples:

```
The energy is $E = mc^2$.

$$
\sum_{i=1}^n a_i = \frac{n(n+1)}{2}
$$
```

> In the source, `$$...$$` may span several lines (Obsidian/Pandoc style);
> `$...$` must open and close on the same line.

## Diagrams

A code block with language `mermaid` or `plantuml` is **previewed as an image**
right below the block, without touching the code (which stays editable) or the
saved Markdown.

- It requires the corresponding tool to be installed: **`plantuml`** (with Java)
  for PlantUML, or **`mmdc`** (mermaid-cli, with Node) for Mermaid.
- If the tool is missing, a notice with the installation command for your
  operating system appears below the block; the block stays as code.
- The image is presentation only: it is not written to the Markdown and does not
  count as an unsaved change.
- **View → Preview diagrams** turns this automatic preview on or off (on by
  default). Turn it off if you prefer to keep the blocks as code — for instance
  when you already insert a pre-rendered image below the block yourself and don't
  want to see it twice.

For example, a code block tagged `mermaid` containing `flowchart LR  A --> B
--> C` is previewed as the corresponding flowchart.

## Spell checking

- Underlines misspelled words in red according to the **document language**
  (taken from the `lang` front matter, the language setting or the system). It
  does not check code, formulas or links.
- **Right-click** on an underlined word offers **suggestions** (a click replaces
  it), **Add to dictionary** (a permanent personal list) and **Ignore** (for the
  session).
- It is turned on/off in **View → Spell checking**, and the language is set in
  **View → Spell-check language** (or left automatic).
- It needs Hunspell dictionaries: on Linux, the system ones (`hunspell-es`,
  `hunspell-en-us`…); on Windows/macOS they ship with the application.

## Find and replace

- **Find** (Ctrl+F) opens a bottom bar with fields to find and replace, plus
  options (match case, whole word, regex). **Replace…** (Ctrl+H) opens the same
  bar with the focus on the replace field. ESC closes it.
- **Find next** (F3) and **Find previous** (Shift+F3) repeat the last search
  without going back to the bar, even if it is closed; if you haven't searched
  for anything yet, F3 opens the bar. The search wraps around at the end.
- The bar highlights **all** matches in the document and shows an **"N of M"** counter (which match you're on, out of how many). **Replace all** replaces them all at once.
- As you type, the first match from the cursor onwards is selected, in a different
  color from the rest; Enter moves on to the next one.

## Document outline

The left side panel shows the heading outline (TOC): it updates as you type and,
when you click an entry, the cursor jumps to that heading. It is shown/hidden
with F9. With **F6** you move keyboard focus to the outline (showing
it if hidden); there, the arrow keys move through the headings and **Enter**
jumps to the selected one and returns focus to the editor. Pressing
**F6** again simply returns focus to the editor.

The **filter field** at the top of the panel shows only the headings matching what
you type (and their ancestors); the **⊞/⊟** buttons expand or collapse everything.
The folding you set is **kept** even as you keep editing.

In **JSON, XML, SVG, YAML, TOML and INI** files, the panel shows their keys, sections or
elements: you can filter them and jump to them in the same way, but not reorder them by
dragging. List items show their position and their first value, to tell them apart.

You can **drag** an outline entry to **reorder** that section —its heading, its
content and its subsections— within the document, without changing its level.
Also, **Insert → Table of contents (TOC)** dumps a nested list of the headings
into the document. **View → Go to heading…** (Ctrl+G) jumps to a heading by
typing part of its text, and **Go to line…** (Ctrl+L) takes the cursor to a line
number (in the source view, to the Markdown line). The **Command palette**
(Ctrl+Shift+P) finds and runs any menu action by typing part of its name.

## Document statistics

- **View → Document statistics…** shows words, characters (with and without
  spaces), paragraphs, sentences and estimated reading time (of the document or
  the selection).
- **View → Show word count** enables a permanent counter in the status bar.
- **View → Show line and column** shows the cursor position (line and column) in
  the status bar.

## Distraction-free mode

**View → Distraction-free mode** (F11) enters full screen with the menu and toolbars
hidden and the text centered in a reading column. The outline, if visible, stays
attached to the central block. ESC or F11 leave.

## Focus mode

**View → Focus Mode** (F12) helps you concentrate on what you are writing without
leaving the normal window. A single switch turns on two things at once:

- **Typewriter**: the cursor's line stays vertically centered. As you write, the
  text scrolls so the active line stays at mid-height, instead of creeping toward
  the bottom edge.
- **Dimming**: the whole document looks faded except for the paragraph where the
  cursor is, which stands out crisply.

It works in the visual editor and in the source view, and it is **independent**
of distraction-free mode (F11): you can use both at once or each on its own.

## Source view

**View → Markdown source** (Ctrl+Shift+M) toggles between the visual editor and
a plain-text editor, full screen, with the raw Markdown. Changes in the source
mode are committed to the document when you return to the visual mode.

**View → Split view** (Ctrl+Shift+D) shows both at once, side by side: the visual
editor and the source code, synchronized (what you type in one is reflected in
the other). It is mutually exclusive with the full-screen source mode.

In the source view there are keyboard **line commands** for the cursor's line:
**Alt+↑ / Alt+↓** move the line up/down, **Ctrl+D** duplicates it,
**Ctrl+Shift+K** deletes it and **Ctrl+J** joins it with the next.

**View → Line numbers** numbers the lines in the code editor. It starts switched on for
data, code and HTML, and off for Markdown and plain text; your choice is remembered
separately for each group. No numbers are shown in the visual view or in
distraction-free mode.

When you write data or code, the editor lends a hand: **Enter** keeps the indentation and
increases it after `{`, `[` or a YAML key; **Tab** and **Shift+Tab** indent or unindent the
selected lines the way the file already does (always with spaces in YAML); brackets and
quotes close by themselves, and when the cursor touches a bracket, its partner is
highlighted. **Edit → Comment or uncomment lines** (Ctrl+/) works in all these formats
except JSON, which has no comments.

**Edit → Format JSON or XML** (Ctrl+Shift+I) puts each item on its own line, and **Minify JSON
or XML** removes unnecessary spaces. The content does not change: in XML, anything that mixes
text and tags is left as it is, because spaces matter there. If the file has an error, the
cursor goes to it and nothing is changed. Both also work with SVG files.

## Export and print

**File → Export** offers **PDF**, **HTML**, **ODF (.odt)**, **DOCX (.docx)**,
**LaTeX (.tex)**, **EPUB (.epub)** and **plain text (.txt)**. In ODF, DOCX, LaTeX
and EPUB the document language is embedded (taken from the `lang`/`language`
front matter, the application setting or, as a last resort, the system language).
In **PDF**, the title and author are embedded when present in the front matter
(`title`, `author`).

You can also export **only the selection to PDF** and use the **Print preview**.

**File → Print** (Ctrl+P) opens the system dialog; **Print selection** prints
only what is selected.

**View → Page numbers when printing** (on by default) adds the page number in the
footer (`N / M`) when printing and when exporting to PDF.

## Themes and appearance

- **Edit → Preferences…** (Ctrl+,) gathers the most common settings (theme, warm light, line spacing, current-line highlight, focus mode, page numbers) in a tabbed dialog.
- **View → Theme** offers Light, Dark, GitHub Light, GitHub Dark, Monokai, High contrast, Solarized Light and Solarized Dark. **Follow the system** matches the light/dark theme to the OS.
- **View → Theme → Warm night light** dims the background blues according to the time.
- **View → Line spacing** sets the editor's line height: Single, 1.5 lines or Double.
- **View → Highlight the current line** marks the cursor's line with a subtle background.
- **Zoom**: Ctrl+mouse wheel, Ctrl++ / Ctrl+- and **Normal Size** (Ctrl+0) scale
  the whole interface (not just the editor text).
- **View → Language** changes the interface language; it applies instantly
  (recreates the window).

## Automatic recovery

While you edit, the content is auto-saved every few seconds into a draft copy.
If the application closes abnormally, on reopening it offers to recover what you
were writing.

## Accessibility

- **Screen readers**: the editor, the outline panel, the search fields and the other controls have accessible names; status messages (saved, “not found”, changes on disk…) are also announced aloud.
- **Keyboard only**: every action has a shortcut or a menu entry (F10 or Alt opens the menu bar). See the [Shortcuts](#shortcuts) table.
- **Contrast and size**: the **High contrast** theme and the whole-interface **zoom** help with low vision; the starting font size is the system’s.
- **Focus**: the focused element is highlighted with the theme’s selection colour.

## Shortcuts

| Action                    | Shortcut         |
|---------------------------|------------------|
| New                       | Ctrl+N           |
| Close tab                 | Ctrl+W           |
| Reopen closed tab         | Ctrl+Shift+R     |
| Next / previous tab       | Ctrl+PageDown / Ctrl+PageUp (or Ctrl+Tab / Ctrl+Shift+Tab) |
| Open                      | Ctrl+O           |
| Save                      | Ctrl+S           |
| Save as                   | Ctrl+Shift+S     |
| Print                     | Ctrl+P           |
| Preferences               | Ctrl+,           |
| Undo / Redo               | Ctrl+Z / Ctrl+Y  |
| Bold / Italic             | Ctrl+B / Ctrl+I  |
| Underline / Strikethrough | Ctrl+U / Ctrl+Shift+X |
| Inline code               | Ctrl+E           |
| Link                      | Ctrl+K           |
| Highlight (==mark==)      | Ctrl+Shift+H     |
| Superscript / Subscript   | Ctrl+Shift+E / Ctrl+Shift+- |
| Paste as plain text       | Ctrl+Shift+V     |
| Paste as Markdown         | Ctrl+Alt+V       |
| Find / Replace            | Ctrl+F / Ctrl+H  |
| Find next/previous        | F3 / Shift+F3    |
| Heading H1 … H6           | Ctrl+1 … Ctrl+6  |
| Promote / demote heading  | Ctrl+Shift+[ / Ctrl+Shift+] |
| Bullet / numbered / task list | Ctrl+Shift+U / Ctrl+Shift+O / Ctrl+Shift+T |
| Increase / decrease indent | Ctrl+] / Ctrl+[ |
| Quote                     | Ctrl+Shift+Q     |
| Code block                | Ctrl+Shift+K     |
| Insert formula            | Ctrl+Shift+F     |
| Insert footnote           | Ctrl+Shift+N     |
| Go to heading             | Ctrl+G           |
| Go to line                | Ctrl+L           |
| Follow link               | Ctrl+Enter       |
| Go back after a link      | Alt+←            |
| Command palette           | Ctrl+Shift+P     |
| Focus outline / back to editor | F6     |
| Markdown source view      | Ctrl+Shift+M     |
| Split view                | Ctrl+Shift+D     |
| Move line ↑ / ↓ (source)  | Alt+↑ / Alt+↓    |
| Duplicate / delete / join line (source) | Ctrl+D / Ctrl+Shift+K / Ctrl+J |
| Comment lines (code) | Ctrl+/ |
| Format JSON or XML | Ctrl+Shift+I |
| Outline                   | F9               |
| Distraction-free          | F11              |
| Focus Mode                | F12              |
| Zoom + / − / Normal       | Ctrl++ / Ctrl+− / Ctrl+0 |
| Help                      | F1               |

> **Ctrl+Shift+K** does two things depending on where you are: in the visual
> editor it applies a **code block**; in the source view it **deletes the line**.
> They don't clash because the formatting actions are disabled while the source
> panel has the focus.
