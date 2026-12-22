// Monaco with only what a C++ file needs, bundled so that it works offline.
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
    root: [language.tokenizer.root![0]!, [/(?:std\b|[A-Z]\w*)/, 'type'], ...language.tokenizer.root!.slice(1)],
    // Only "own.h" has the colour of a string.
    include: [
      [/(\s*)(<[^<>]*>)/, ['', { token: 'delimiter', next: '@pop' }]],
      [/(\s*)("[^"]*")/, ['', { token: 'string', next: '@pop' }]],
      [/$/, { token: '', next: '@pop' }],
    ],
  },
});

monaco.editor.defineTheme('quantdevprep', {
  base: 'vs-dark',
  inherit: false,
  rules: [
    { token: '', foreground: 'dbe1e8', background: '0b0d10' },
    { token: 'comment', foreground: '8792a0' },
    { token: 'keyword', foreground: '9db7dc' },
    { token: 'annotation', foreground: '9db7dc' },
    { token: 'string', foreground: 'dcb98a' },
    { token: 'number', foreground: 'dcb98a' },
    { token: 'type', foreground: 'b9c9dd' },
  ],
  colors: {
    'editor.background': '#0b0d10', 'editor.foreground': '#dbe1e8',
    'editorLineNumber.foreground': '#8792a0', 'editorLineNumber.activeForeground': '#8792a0',
    'editorCursor.foreground': '#e8a33d', 'editor.selectionBackground': '#4a3a1c', 'editor.inactiveSelectionBackground': '#33291a',
    'editor.wordHighlightBackground': '#262d36', 'editor.wordHighlightStrongBackground': '#262d36', 'editor.selectionHighlightBackground': '#262d36',
    'editor.findMatchBackground': '#6b4e20', 'editor.findMatchHighlightBackground': '#3a2c14',
    'editorBracketMatch.background': '#262d36', 'editorBracketMatch.border': '#3b4552',
    'editorWidget.background': '#101418', 'editorWidget.border': '#3b4552', 'widget.shadow': '#00000000',
    'input.background': '#0b0d10', 'input.border': '#3b4552', 'input.foreground': '#dbe1e8', focusBorder: '#e8a33d',
    'inputOption.activeBackground': '#271f12', 'inputOption.activeBorder': '#e8a33d',
    'menu.background': '#101418', 'menu.foreground': '#dbe1e8', 'menu.selectionBackground': '#271f12', 'menu.selectionForeground': '#dbe1e8', 'menu.border': '#3b4552',
    'scrollbarSlider.background': '#3b455299', 'scrollbarSlider.hoverBackground': '#3b4552', 'scrollbarSlider.activeBackground': '#3b4552',
    'scrollbar.shadow': '#00000000',
    ...Object.fromEntries([1, 2, 3, 4, 5, 6].map((n) => [`editorBracketHighlight.foreground${n}`, '#dbe1e8'])),
    'editorBracketHighlight.unexpectedBracket.foreground': '#dbe1e8',
  },
});
monaco.editor.setTheme('quantdevprep');

export { monaco };
