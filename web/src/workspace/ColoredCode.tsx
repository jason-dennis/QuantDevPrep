import { useEffect, useState } from 'react';
import type { Language } from '../../../server/api-types.ts';
import { monaco } from './monaco.ts';

/** The HTML of every line with the colours of the editor, or null until they are known. Monaco escapes the code itself. */
export function useColoredLines(text: string, language: Language): string[] | null {
  const [colored, setColored] = useState<{ text: string; lines: string[] } | null>(null);
  useEffect(() => {
    let current = true;
    void monaco.editor.colorize(text, language, { tabSize: 4 }).then((html) => { if (current) setColored({ text, lines: html.split('<br/>') }); });
    return () => { current = false; };
  }, [text, language]);
  return colored?.text === text ? colored.lines : null;
}

/** Read-only code. */
export function ColoredCode({ text, label, language }: { text: string; label: string; language: Language }) {
  const lines = useColoredLines(text.trimEnd(), language);
  return lines
    ? <pre className="solution-code" tabIndex={0} aria-label={label} dangerouslySetInnerHTML={{ __html: lines.join('<br/>') }} />
    : <pre className="solution-code" tabIndex={0} aria-label={label}>{text}</pre>;
}
