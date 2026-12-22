import type { ReactNode } from 'react';

type Block =
  | { kind: 'text' | 'heading' | 'item'; text: string }
  | { kind: 'code'; text: string };

function parse(source: string): Block[] {
  const blocks: Block[] = [];
  let open: Block | null = null;
  let code: string[] | null = null;
  for (const line of source.split(/\r?\n/)) {
    if (/^```/.test(line)) {
      if (code) blocks.push({ kind: 'code', text: code.join('\n') });
      code = code ? null : [];
      open = null;
    } else if (code) {
      code.push(line);
    } else if (!line.trim()) {
      open = null;
    } else if (/^#+ /.test(line)) {
      blocks.push({ kind: 'heading', text: line.replace(/^#+ /, '') });
      open = null;
    } else if (/^- /.test(line)) {
      open = { kind: 'item', text: line.slice(2) };
      blocks.push(open);
    } else if (open) {
      open.text += ` ${line.trim()}`;
    } else {
      open = { kind: 'text', text: line.trim() };
      blocks.push(open);
    }
  }
  if (code) blocks.push({ kind: 'code', text: code.join('\n') });
  return blocks;
}

/** Text with `inline code`. */
export function Inline({ text }: { text: string }): ReactNode {
  return text.split(/(`[^`]+`)/).map((part, i) =>
    part.length > 2 && part.startsWith('`') ? <code key={i} className="inline-code">{part.slice(1, -1)}</code> : part);
}

/** The small part of Markdown that docs/problem-format.md describes. */
export function Markdown({ source }: { source: string }): ReactNode {
  return parse(source).map((block, i) => {
    switch (block.kind) {
      case 'code': return <pre key={i} className="md-code">{block.text}</pre>;
      case 'heading': return <h3 key={i} className="md-heading"><Inline text={block.text} /></h3>;
      case 'item': return <div key={i} className="md-item"><span aria-hidden="true">–</span><span><Inline text={block.text} /></span></div>;
      default: return <p key={i}><Inline text={block.text} /></p>;
    }
  });
}
