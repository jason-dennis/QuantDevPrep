// Reads Python test files without running Python, because problems are checked
// on computers without it too.

/** The modules of the standard library in Python 3.11 to 3.14. A file with such a name would replace the module. */
const STANDARD_LIBRARY = new Set(`
  abc aifc annotationlib antigravity argparse array ast asynchat asyncio asyncore atexit audioop base64 bdb binascii bisect builtins
  bz2 cProfile calendar cgi cgitb chunk cmath cmd code codecs codeop collections colorsys compileall compression concurrent
  configparser contextlib contextvars copy copyreg crypt csv ctypes curses dataclasses datetime dbm decimal difflib dis distutils
  doctest email encodings ensurepip enum errno faulthandler fcntl filecmp fileinput fnmatch fractions ftplib functools gc genericpath
  getopt getpass gettext glob graphlib grp gzip hashlib heapq hmac html http idlelib imaplib imghdr imp importlib inspect io
  ipaddress itertools json keyword lib2to3 linecache locale logging lzma mailbox mailcap marshal math mimetypes mmap modulefinder
  msilib msvcrt multiprocessing netrc nis nntplib nt ntpath nturl2path numbers opcode operator optparse os ossaudiodev pathlib pdb
  pickle pickletools pipes pkgutil platform plistlib poplib posix posixpath pprint profile pstats pty pwd py_compile pyclbr pydoc
  pydoc_data pyexpat queue quopri random re readline reprlib resource rlcompleter runpy sched secrets select selectors shelve shlex
  shutil signal site smtpd smtplib sndhdr socket socketserver spwd sqlite3 sre_compile sre_constants sre_parse ssl stat statistics
  string stringprep struct subprocess sunau symtable sys sysconfig syslog tabnanny tarfile telnetlib tempfile termios textwrap this
  threading time timeit tkinter token tokenize tomllib trace traceback tracemalloc tty turtle turtledemo types typing unicodedata
  unittest urllib uu uuid venv warnings wave weakref webbrowser winreg winsound wsgiref xdrlib xml xmlrpc zipapp zipfile zipimport
  zlib zoneinfo
  __future__ __hello__ __phello__ _abc _aix_support _android_support _apple_support _ast _ast_unparse _asyncio _bisect _blake2
  _bootsubprocess _bz2 _codecs _codecs_cn _codecs_hk _codecs_iso2022 _codecs_jp _codecs_kr _codecs_tw _collections _collections_abc
  _colorize _compat_pickle _compression _contextvars _crypt _csv _ctypes _curses _curses_panel _datetime _dbm _decimal _elementtree
  _frozen_importlib _frozen_importlib_external _functools _gdbm _hashlib _heapq _hmac _imp _interpchannels _interpqueues _interpreters
  _io _ios_support _json _locale _lsprof _lzma _markupbase _md5 _msi _multibytecodec _multiprocessing _opcode _opcode_metadata
  _operator _osx_support _overlapped _pickle _posixshmem _posixsubprocess _py_abc _py_warnings _pydatetime _pydecimal _pyio _pylong
  _pyrepl _queue _random _remote_debugging _scproxy _sha1 _sha2 _sha256 _sha3 _sha512 _signal _sitebuiltins _socket _sqlite3 _sre _ssl
  _stat _statistics _string _strptime _struct _suggestions _symtable _sysconfig _thread _threading_local _tkinter _tokenize
  _tracemalloc _types _typing _uuid _warnings _weakref _weakrefset _winapi _wmi _zoneinfo _zstd
`.trim().split(/\s+/));
const TEST_PROGRAM = new Set(['qdp_test', 'qdp_tests', 'run_tests']);
const PACKAGES = new Set(['numpy', 'pandas']);
const KEYWORDS = new Set(`False None True and as assert async await break class continue def del elif else except finally for from
  global if import in is lambda nonlocal not or pass raise return try while with yield`.split(/\s+/));

/** Why Python could not import a file or folder with this name, or '' if it can. */
export function moduleNameIssue(name: string): string {
  if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(name))
    return `"${name}" is not a valid module name. Use only letters, digits and _, and do not start with a digit.`;
  if (KEYWORDS.has(name)) return `"${name}" is a keyword of Python, so this file could not be imported. Use another name.`;
  if (TEST_PROGRAM.has(name)) return `"${name}" is reserved for the test program of QuantDevPrep. Use another name.`;
  if (STANDARD_LIBRARY.has(name)) return `"${name}" is a module of the standard library. Use another name.`;
  if (PACKAGES.has(name)) return `"${name}" is a package that problems can use. Use another name.`;
  return '';
}

/** Stands for a character of a string. It is not white space, so strings still count as code. */
const TEXT = '\u0001';

/** Blanks comments and strings, and keeps every position the same. */
function plainCode(code: string): string {
  return code.replace(/("""|''')(?:\\[\s\S]|(?!\1)[^\\])*\1|"(?:\\[\s\S]|[^"\\\n])*"|'(?:\\[\s\S]|[^'\\\n])*'|#[^\n]*/g,
    (m) => m.replace(/[^\n]/g, m.startsWith('#') ? ' ' : TEXT));
}

export interface PythonTest {
  name: string;
  isAsync: boolean;
  hasParameters: boolean;
  /** Positions in the file: the line with "def", the first character after its colon, and the end of the function. */
  start: number;
  body: number;
  end: number;
}

/** The functions at the top level whose name starts with test_, like python/run_tests.py finds them. */
export function findTests(code: string): PythonTest[] {
  const plain = plainCode(code);
  return [...plain.matchAll(/^(async[ \t]+)?def[ \t]+(test_[\p{L}\p{N}_]*)/gmu)].map((match) => {
    const start = match.index;
    let depth = 0;
    /** The next position where `stop` holds outside of brackets. */
    const scan = (from: number, stop: (i: number) => boolean): number => {
      for (let i = from; i < plain.length; i++) {
        if (depth === 0 && stop(i)) return i;
        if ('([{'.includes(plain[i]!)) depth++;
        else if (')]}'.includes(plain[i]!)) depth = Math.max(0, depth - 1);
      }
      return plain.length;
    };
    const colon = scan(start + match[0].length, (i) => plain[i] === ':');
    const open = plain.indexOf('(', start);
    let close = open;
    for (let level = 0; close >= 0 && close < colon; close++) {
      if (plain[close] === '(') level++;
      else if (plain[close] === ')' && --level === 0) break;
    }
    // The function ends where the next statement starts in the first column.
    const next = scan(colon + 1, (i) => plain[i - 1] === '\n' && !/[\s\u0001]/.test(plain[i]!));
    return {
      name: match[2]!, isAsync: match[1] !== undefined,
      hasParameters: open >= 0 && open < colon && plain.slice(open + 1, close).trim() !== '',
      start, body: Math.min(colon + 1, code.length),
      end: start + plain.slice(start, next).trimEnd().length,
    };
  });
}

/** The statements of a test, without their indentation. */
export function pythonTestBody(code: string, name: string): string {
  const test = findTests(code).find((t) => t.name === name);
  if (!test) return '';
  const body = code.slice(test.body, test.end);
  const first = /^[ \t]*(?:#[^\n]*)?\n/.exec(body);
  if (!first) return body.trim();
  const lines = body.slice(first[0].length).split('\n');
  const indent = Math.min(...lines.filter((l) => l.trim()).map((l) => l.search(/\S/)));
  return Number.isFinite(indent) ? lines.map((l) => l.slice(indent)).join('\n').trim() : '';
}
