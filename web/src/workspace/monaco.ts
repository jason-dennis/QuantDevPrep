// Monaco with only what C++ and Python files need, bundled so that it works offline.
import 'monaco-editor/features/bracketMatching/register.js';
import 'monaco-editor/features/caretOperations/register.js';
import 'monaco-editor/features/clipboard/register.js';
import 'monaco-editor/features/codeEditor/register.js';
import 'monaco-editor/features/codicon/register.js';
import 'monaco-editor/features/comment/register.js';
import 'monaco-editor/features/contextmenu/register.js';
import 'monaco-editor/features/cursorUndo/register.js';
import 'monaco-editor/features/find/register.js';
import 'monaco-editor/features/indentation/register.js';
import 'monaco-editor/features/lineSelection/register.js';
import 'monaco-editor/features/linesOperations/register.js';
import 'monaco-editor/features/multicursor/register.js';
import 'monaco-editor/features/readOnlyMessage/register.js';
import 'monaco-editor/features/smartSelect/register.js';
import 'monaco-editor/features/toggleTabFocusMode/register.js';
import 'monaco-editor/features/wordHighlighter/register.js';
import 'monaco-editor/features/wordOperations/register.js';
import 'monaco-editor/features/wordPartOperations/register.js';
import * as monaco from 'monaco-editor/editor/editor.api.js';
import EditorWorker from 'monaco-editor/editor/editor.worker.js?worker';
import { conf, language } from 'monaco-editor/languages/definitions/cpp/cpp.js';
import { conf as pythonConf, language as python } from 'monaco-editor/languages/definitions/python/python.js';
import { getTheme, onThemeChange } from '../theme.ts';

self.MonacoEnvironment = { getWorker: () => new EditorWorker() };

monaco.languages.register({ id: 'cpp' });
monaco.languages.setLanguageConfiguration('cpp', conf);
/** The keywords of C++20. Monaco's own list has words of old Microsoft dialects, like in, value and array. */
const KEYWORDS = `alignas alignof asm auto bool break case catch char char8_t char16_t char32_t class co_await co_return co_yield
  concept const const_cast consteval constexpr constinit continue decltype default delete do double dynamic_cast else enum explicit
  export extern false final float for friend goto if inline int long mutable namespace new noexcept nullptr operator override private
  protected public register reinterpret_cast requires return short signed sizeof static static_assert static_cast struct switch
  template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while`.split(/\s+/);

monaco.languages.setMonarchTokensProvider('cpp', {
  ...language,
  keywords: KEYWORDS,
  tokenizer: {
    ...language.tokenizer,
    // Names like OrderBook, and std, get the colour of a type.
    root: [
      language.tokenizer.root![0]!,
      [/(?:std\b|[A-Z]\w*)/, 'type'],
      // A name in front of a bracket is a function, unless it is a word like if.
      [/[a-z_]\w*(?=\s*\()/, { cases: { '@keywords': 'keyword', '@default': 'function' } }],
      ...language.tokenizer.root!.slice(1),
    ],
    // Only "own.h" has the colour of a string.
    include: [
      [/(\s*)(<[^<>]*>)/, ['', { token: 'delimiter', next: '@pop' }]],
      [/(\s*)("[^"]*")/, ['', { token: 'string', next: '@pop' }]],
      [/$/, { token: '', next: '@pop' }],
    ],
  },
});

monaco.languages.register({ id: 'python' });
monaco.languages.setLanguageConfiguration('python', pythonConf);
monaco.languages.setMonarchTokensProvider('python', {
  ...python,
  // Monaco's own list also has the names of built-in functions, and words of Python 2.
  keywords: `False None True and as assert async await break case class continue def del elif else except finally for from global if
    import in is lambda match nonlocal not or pass raise return self try while with yield`.split(/\s+/),
  builtinTypes: 'bool bytearray bytes complex dict float frozenset int list object set str tuple type'.split(' '),
  tokenizer: {
    ...python.tokenizer,
    root: [
      { include: '@whitespace' },
      // A comment can also stand after code, and a string can have a prefix.
      [/#.*$/, 'comment'],
      [/[rRbBuU]{1,2}(?=['"])/, 'string'],
      { include: '@numbers' },
      { include: '@strings' },
      [/[,:;]/, 'delimiter'],
      [/[{}\[\]()]/, '@brackets'],
      [/@[a-zA-Z_][\w.]*/, 'function'],
      [/[A-Z]\w*/, { cases: { '@keywords': 'keyword', '@default': 'type' } }],
      [/[a-z_]\w*(?=\s*\()/, { cases: { '@keywords': 'keyword', '@builtinTypes': 'type', '@default': 'function' } }],
      [/[a-z_]\w*/, { cases: { '@keywords': 'keyword', '@builtinTypes': 'type', '@default': 'identifier' } }],
    ],
  },
});

/** Takes the colours of the page, so styles.css is the only place that has them. */
function applyTheme(): void {
  const style = getComputedStyle(document.documentElement);
  const c = (name: string): string => style.getPropertyValue(`--${name}`).trim();
  const [bg, panel, raised, text, line, accent, selection] =
    [c('bg'), c('panel'), c('raised'), c('text'), c('line-strong'), c('accent'), c('selection')];
  const rule = (token: string, name: string) => ({ token, foreground: c(name).slice(1) });
  // Defining a theme again also updates code that is already on the page.
  monaco.editor.defineTheme('quantdevprep', {
    base: getTheme() === 'light' ? 'vs' : 'vs-dark',
    inherit: false,
    rules: [
      { ...rule('', 'text'), background: bg.slice(1) },
      rule('comment', 'code-comment'), rule('keyword', 'code-keyword'), rule('annotation', 'code-keyword'),
      rule('string', 'code-string'), rule('number', 'code-number'), rule('type', 'code-type'), rule('function', 'code-function'),
    ],
    colors: {
      'editor.background': bg, 'editor.foreground': text,
      'editorLineNumber.foreground': c('faint'), 'editorLineNumber.activeForeground': text,
      'editorCursor.foreground': accent, 'editor.selectionBackground': selection, 'editor.inactiveSelectionBackground': raised,
      'editor.wordHighlightBackground': raised, 'editor.wordHighlightStrongBackground': raised, 'editor.selectionHighlightBackground': raised,
      'editor.findMatchBackground': c('match'), 'editor.findMatchHighlightBackground': c('accent-bg'),
      'editorBracketMatch.background': c('line'), 'editorBracketMatch.border': '#00000000',
      'editorWidget.background': panel, 'editorWidget.foreground': text, 'editorWidget.border': line, 'widget.shadow': '#00000000',
      'input.background': bg, 'input.border': line, 'input.foreground': text, focusBorder: accent,
      'inputOption.activeBackground': c('accent-bg'), 'inputOption.activeForeground': text, 'inputOption.activeBorder': accent,
      'menu.background': panel, 'menu.foreground': text, 'menu.selectionBackground': c('accent-bg'), 'menu.selectionForeground': text, 'menu.border': line,
      'scrollbarSlider.background': `${line}99`, 'scrollbarSlider.hoverBackground': line, 'scrollbarSlider.activeBackground': line,
      'scrollbar.shadow': '#00000000',
      ...Object.fromEntries([1, 2, 3, 4, 5, 6].map((n) => [`editorBracketHighlight.foreground${n}`, text])),
      'editorBracketHighlight.unexpectedBracket.foreground': text,
    },
  });
  monaco.editor.setTheme('quantdevprep');
}
applyTheme();
onThemeChange(applyTheme);

export { monaco };
