import { useEffect, useState } from 'react';
import { monaco } from './monaco.ts';

/** The HTML of every line with the colours of the editor, or null until they are known. Monaco escapes the code itself. */
export function useColoredLines(text: string): string[] | null {
  const [colored, setColored] = useState<{ text: string; lines: string[] } | null>(null);
  useEffect(() => {
    let current = true;
    void monaco.editor.colorize(text, 'cpp', { tabSize: 4 }).then((html) => { if (current) setColored({ text, lines: html.split('<br/>') }); });
    return () => { current = false; };
  }, [text]);
  return colored?.text === text ? colored.lines : null;
}

/** Read-only code. */
export function ColoredCode({ text, label }: { text: string; label: string }) {
  const lines = useColoredLines(text.trimEnd());
  return lines
    ? <pre className="solution-code" tabIndex={0} aria-label={label} dangerouslySetInnerHTML={{ __html: lines.join('<br/>') }} />
    : <pre className="solution-code" tabIndex={0} aria-label={label}>{text}</pre>;
}
