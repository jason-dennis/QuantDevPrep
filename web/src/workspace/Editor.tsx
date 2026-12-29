import { useEffect, useRef } from 'react';
import type { Language, WorkspaceView } from '../../../server/api-types.ts';
import { monaco } from './monaco.ts';

type File = WorkspaceView['files'][number];

interface EditorProps {
  language: Language;
  files: File[];
  path: string;
  /** Lines with errors, by file. */
  marks: Record<string, number[]>;
  /** Scrolls to a line. A new object scrolls again. */
  target: { path: string; line: number } | null;
  onEdit: (path: string, content: string) => void;
  /** Replaces the text of a file, as one step that can be undone. A new object replaces it again. */
  replacement?: { path: string; content: string } | null;
}

/** One Monaco editor with a model per file, so every file keeps its own undo history. */
export function Editor({ language, files, path, marks, target, onEdit, replacement = null }: EditorProps) {
  const host = useRef<HTMLDivElement>(null);
  const editor = useRef<monaco.editor.IStandaloneCodeEditor>(null);
  const models = useRef(new Map<string, monaco.editor.ITextModel>());
  const views = useRef(new Map<string, monaco.editor.ICodeEditorViewState | null>());
  const shown = useRef('');
  const edit = useRef(onEdit);
  useEffect(() => { edit.current = onEdit; });

  useEffect(() => {
    const created = monaco.editor.create(host.current!, {
      model: null, theme: 'quantdevprep', automaticLayout: true,
      fontFamily: "'IBM Plex Mono', ui-monospace, 'SF Mono', Menlo, Consolas, monospace", fontSize: 14, lineHeight: 22,
      lineNumbersMinChars: 5, lineDecorationsWidth: 13, glyphMargin: false, folding: false, minimap: { enabled: false },
      padding: { top: 8, bottom: 8 }, renderLineHighlight: 'none', scrollBeyondLastLine: false, overviewRulerLanes: 0,
      hideCursorInOverviewRuler: true, overviewRulerBorder: false, guides: { indentation: false }, stickyScroll: { enabled: false },
      scrollbar: { verticalScrollbarSize: 10, horizontalScrollbarSize: 10 },
      quickSuggestions: false, suggestOnTriggerCharacters: false, wordBasedSuggestions: 'off',
    });
    editor.current = created;
    const all = models.current;
    // Monaco measures the font once, which has to happen after it has loaded.
    void document.fonts.load("14px 'IBM Plex Mono'").then(() => monaco.editor.remeasureFonts());
    return () => {
      created.dispose();
      for (const model of all.values()) model.dispose();
      all.clear();
      shown.current = '';
    };
  }, []);

  useEffect(() => {
    for (const file of files) {
      const known = models.current.get(file.path);
      // The user's own text is never replaced. The tests change with the stage.
      if (known) {
        if (file.readOnly && known.getValue() !== file.content) known.setValue(file.content);
        continue;
      }
      const model = monaco.editor.createModel(file.content, language);
      model.updateOptions({ tabSize: 4, insertSpaces: true });
      if (!file.readOnly) model.onDidChangeContent(() => edit.current(file.path, model.getValue()));
      models.current.set(file.path, model);
    }
  }, [files, language]);

  const readOnly = files.find((f) => f.path === path)?.readOnly ?? true;
  useEffect(() => {
    const e = editor.current!;
    if (shown.current !== path) {
      if (shown.current) views.current.set(shown.current, e.saveViewState());
      e.setModel(models.current.get(path) ?? null);
      e.restoreViewState(views.current.get(path) ?? null);
      shown.current = path;
    }
    e.updateOptions({ readOnly, ariaLabel: path });
  }, [path, readOnly]);

  useEffect(() => {
    const model = models.current.get(path);
    if (!model) return;
    const lines = [...new Set(marks[path] ?? [])].filter((n) => n >= 1 && n <= model.getLineCount());
    const ids = model.deltaDecorations([], lines.map((n) => ({
      range: new monaco.Range(n, 1, n, 1),
      options: { isWholeLine: true, className: 'error-line', marginClassName: 'error-line', lineNumberClassName: 'error-number' },
    })));
    return () => { if (!model.isDisposed()) model.deltaDecorations(ids, []); };
  }, [marks, path]);

  useEffect(() => {
    if (!target || target.path !== path) return;
    editor.current!.setPosition({ lineNumber: target.line, column: 1 });
    editor.current!.revealLineInCenterIfOutsideViewport(target.line);
    editor.current!.focus();
  }, [target, path]);

  useEffect(() => {
    const model = replacement && models.current.get(replacement.path);
    if (!model) return;
    model.pushStackElement();
    model.pushEditOperations([], [{ range: model.getFullModelRange(), text: replacement.content }], () => null);
    model.pushStackElement();
  }, [replacement]);

  return <div ref={host} className="editor-host" />;
}
