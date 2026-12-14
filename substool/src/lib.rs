use clap::Parser;
use pcre2::bytes::{Captures, Regex, RegexBuilder};
use std::fs::File;
use std::io::{self, BufRead, BufReader, Write};
use std::path::PathBuf;

#[derive(Parser, Debug)]
#[command(
    name = "substool",
    author,
    version,
    about = "Stream-based regex substitution tool using PCRE2",
    long_about = "A stream editor supporting Perl-compatible regular expressions (PCRE2), intended for build-time substitutions."
)]
pub struct Cli {
    #[arg(
        short = 'p',
        help = "Process input line-by-line (Perl -p compatibility)"
    )]
    pub line_by_line: bool,

    #[arg(
        short = 'e',
        long = "expression",
        help = "Substitution expression in the format s<delim><pattern><delim><replacement><delim>[flags][;]",
        action = clap::ArgAction::Append
    )]
    pub expressions: Vec<String>,

    #[arg(
        value_name = "FILE",
        help = "Input file to process (defaults to stdin)"
    )]
    pub input_file: Option<PathBuf>,
}

#[derive(Debug)]
pub struct Substitution {
    pub regex: Regex,
    pub replacement: Vec<u8>,
    pub global: bool,
}

/// Parses a substitution expression of the form:
/// `s<delim><pattern><delim><replacement><delim>[flags][;]`
pub fn parse_subst(expr: &str) -> Result<Substitution, String> {
    let s = expr.trim();
    if !s.starts_with('s') || s.len() < 3 {
        return Err(format!("Invalid substitution expression: {expr}"));
    }

    let mut chars = s[1..].chars();
    let delim = chars.next().unwrap();
    if delim.is_alphanumeric() || delim == '\\' {
        return Err(format!(
            "Delimiter '{delim}' is not a valid separator in: {expr}"
        ));
    }

    let mut parts: Vec<String> = Vec::with_capacity(2);
    let mut current = String::new();
    let mut escaped = false;

    for c in chars {
        if parts.len() < 2 {
            if escaped {
                if c != delim {
                    current.push('\\');
                }
                current.push(c);
                escaped = false;
            } else if c == '\\' {
                escaped = true;
            } else if c == delim {
                parts.push(std::mem::take(&mut current));
            } else {
                current.push(c);
            }
        } else {
            current.push(c);
        }
    }

    if parts.len() < 2 {
        return Err(format!(
            "Incomplete substitution expression (expected 2 delimiters): {expr}"
        ));
    }

    let pattern = &parts[0];
    let replacement = parts[1].as_bytes().to_vec();

    // Parse flags after final delimiter, stripping trailing semicolon and whitespace
    let flags_str = current.trim_end_matches(';').trim();
    let mut global = false;
    let mut builder = RegexBuilder::new();
    builder.utf(true).jit_if_available(true);

    for flag in flags_str.chars() {
        match flag {
            'g' => global = true,
            'i' => {
                builder.caseless(true);
            }
            'm' => {
                builder.multi_line(true);
            }
            's' => {
                builder.dotall(true);
            }
            'x' => {
                builder.extended(true);
            }
            _ => {
                return Err(format!("Unknown flag '{flag}' in expression: {expr}"));
            }
        }
    }

    let regex = builder
        .build(pattern)
        .map_err(|e| format!("Failed to compile regex '{pattern}': {e}"))?;

    Ok(Substitution {
        regex,
        replacement,
        global,
    })
}

/// Expands `$0`, `$1`..`$9`, `${1}`..`${99}`, `\1`..`\9`, `$$`, `\&` in replacement.
pub fn expand_replacement(cap: &Captures, replacement: &[u8], dst: &mut Vec<u8>) {
    let mut i = 0;
    while i < replacement.len() {
        let b = replacement[i];
        if b == b'$' && i + 1 < replacement.len() {
            i += 1;
            let next = replacement[i];
            match next {
                b'$' => {
                    dst.push(b'$');
                    i += 1;
                }
                b'&' | b'0' => {
                    if let Some(m) = cap.get(0) {
                        dst.extend_from_slice(m.as_bytes());
                    }
                    i += 1;
                }
                b'1'..=b'9' => {
                    let group_idx = (next - b'0') as usize;
                    if let Some(m) = cap.get(group_idx) {
                        dst.extend_from_slice(m.as_bytes());
                    }
                    i += 1;
                }
                b'{' => {
                    // e.g. ${1}
                    if let Some(end_brace) = replacement[i..].iter().position(|&x| x == b'}') {
                        let num_slice = &replacement[i + 1..i + end_brace];
                        if let Ok(num_str) = std::str::from_utf8(num_slice)
                            && let Ok(group_idx) = num_str.parse::<usize>()
                            && let Some(m) = cap.get(group_idx)
                        {
                            dst.extend_from_slice(m.as_bytes());
                        }
                        i += end_brace + 1;
                    } else {
                        dst.push(b'$');
                        dst.push(b'{');
                        i += 1;
                    }
                }
                _ => {
                    dst.push(b'$');
                }
            }
        } else if b == b'\\' && i + 1 < replacement.len() {
            i += 1;
            let next = replacement[i];
            match next {
                b'1'..=b'9' => {
                    let group_idx = (next - b'0') as usize;
                    if let Some(m) = cap.get(group_idx) {
                        dst.extend_from_slice(m.as_bytes());
                    }
                    i += 1;
                }
                _ => {
                    dst.push(next);
                    i += 1;
                }
            }
        } else {
            dst.push(b);
            i += 1;
        }
    }
}

/// Applies a substitution to a byte slice.
pub fn apply_subst(subst: &Substitution, subject: &[u8]) -> Vec<u8> {
    if subst.global {
        let mut result = Vec::with_capacity(subject.len());
        let mut last_end = 0;
        for cap in subst.regex.captures_iter(subject).flatten() {
            let m = cap.get(0).unwrap();
            result.extend_from_slice(&subject[last_end..m.start()]);
            expand_replacement(&cap, &subst.replacement, &mut result);
            last_end = m.end();
        }
        result.extend_from_slice(&subject[last_end..]);
        result
    } else if let Ok(Some(cap)) = subst.regex.captures(subject) {
        let m = cap.get(0).unwrap();
        let mut result = Vec::with_capacity(subject.len());
        result.extend_from_slice(&subject[..m.start()]);
        expand_replacement(&cap, &subst.replacement, &mut result);
        result.extend_from_slice(&subject[m.end()..]);
        result
    } else {
        subject.to_vec()
    }
}

/// Executes line-by-line substitutions from `reader` to `writer`.
pub fn process_stream(
    reader: &mut dyn BufRead,
    writer: &mut dyn Write,
    substs: &[Substitution],
) -> io::Result<()> {
    let mut line_buf = Vec::new();
    loop {
        line_buf.clear();
        let bytes_read = reader.read_until(b'\n', &mut line_buf)?;
        if bytes_read == 0 {
            break;
        }

        // Determine line ending (CRLF or LF)
        let (content, ending) = if line_buf.ends_with(b"\r\n") {
            (&line_buf[..line_buf.len() - 2], &b"\r\n"[..])
        } else if line_buf.ends_with(b"\n") {
            (&line_buf[..line_buf.len() - 1], &b"\n"[..])
        } else {
            (&line_buf[..], &b""[..])
        };

        let mut transformed = content.to_vec();
        for subst in substs {
            transformed = apply_subst(subst, &transformed);
        }

        writer.write_all(&transformed)?;
        writer.write_all(ending)?;
    }
    writer.flush()?;
    Ok(())
}

/// Main entry point for the CLI.
pub fn run(cli: Cli, stdout: &mut dyn Write, stdin: &mut dyn BufRead) -> i32 {
    let mut substs = Vec::with_capacity(cli.expressions.len());
    for expr in &cli.expressions {
        match parse_subst(expr) {
            Ok(s) => substs.push(s),
            Err(e) => {
                eprintln!("substool error: {e}");
                return 1;
            }
        }
    }

    let mut reader: Box<dyn BufRead> = match &cli.input_file {
        Some(path) if path.as_os_str() != "-" => match File::open(path) {
            Ok(f) => Box::new(BufReader::new(f)),
            Err(e) => {
                eprintln!("substool error: cannot open '{path:?}': {e}");
                return 1;
            }
        },
        _ => Box::new(stdin),
    };

    if let Err(e) = process_stream(&mut reader, stdout, &substs) {
        eprintln!("substool error: {e}");
        return 1;
    }

    0
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;

    #[test]
    fn test_parse_subst_basic() {
        let s = parse_subst("s/foo/bar/g").unwrap();
        assert!(s.global);
        assert_eq!(s.replacement, b"bar");
        assert_eq!(s.regex.as_str(), "foo");
    }

    #[test]
    fn test_parse_subst_custom_delimiter_and_semicolon() {
        let s = parse_subst("s|QtQuick.Controls.Material|QtQuick.Controls.Fusion|g;").unwrap();
        assert!(s.global);
        assert_eq!(s.replacement, b"QtQuick.Controls.Fusion");
        assert_eq!(s.regex.as_str(), "QtQuick.Controls.Material");
    }

    #[test]
    fn test_parse_subst_lookahead() {
        let s = parse_subst("s|Material.accent(?!\\:)|palette.accent|g;").unwrap();
        assert!(s.global);
        assert_eq!(s.replacement, b"palette.accent");
        assert_eq!(s.regex.as_str(), r"Material.accent(?!\:)");
    }

    #[test]
    fn test_parse_subst_empty_replacement() {
        let s = parse_subst("s|.*Material\\..*||g;").unwrap();
        assert!(s.global);
        assert_eq!(s.replacement, b"");
        assert_eq!(s.regex.as_str(), r".*Material\..*");
    }

    #[test]
    fn test_parse_subst_flags() {
        let s = parse_subst("s/foo/bar/i").unwrap();
        assert!(!s.global);
        let res = apply_subst(&s, b"FOO foo");
        assert_eq!(res, b"bar foo");
    }

    #[test]
    fn test_expand_replacement() {
        let s = parse_subst("s/([a-z]+) ([0-9]+)/$2: $1/g").unwrap();
        let res = apply_subst(&s, b"item 42");
        assert_eq!(res, b"42: item");

        let s2 = parse_subst("s/([a-z]+)/${1}_suffix/g").unwrap();
        let res2 = apply_subst(&s2, b"test");
        assert_eq!(res2, b"test_suffix");

        let s3 = parse_subst(r"s/([a-z]+)/\1_suffix/g").unwrap();
        let res3 = apply_subst(&s3, b"test");
        assert_eq!(res3, b"test_suffix");
    }

    #[test]
    fn test_qml_style_transformation() {
        let input = b"import QtQuick\n\
import QtQuick.Controls.Material\n\
\n\
Label {\n\
    color: Material.accent\n\
    Material.accent: theming.Material.accent\n\
}\n";

        let subst1 = parse_subst("s|QtQuick.Controls.Material|QtQuick.Controls.Fusion|g;").unwrap();
        let subst2 = parse_subst("s|Material.accent(?!\\:)|palette.accent|g;").unwrap();
        let subst3 = parse_subst("s|.*Material\\..*||g;").unwrap();
        let substs = vec![subst1, subst2, subst3];

        let mut reader = Cursor::new(input);
        let mut output = Vec::new();
        process_stream(&mut reader, &mut output, &substs).unwrap();

        let expected = b"import QtQuick\n\
import QtQuick.Controls.Fusion\n\
\n\
Label {\n\
    color: palette.accent\n\
\n\
}\n";
        assert_eq!(
            String::from_utf8_lossy(&output),
            String::from_utf8_lossy(expected)
        );
    }

    #[test]
    fn test_crlf_preservation() {
        let input = b"line 1\r\nline 2 with foo\r\nline 3\r\n";
        let subst = parse_subst("s/foo/bar/g").unwrap();
        let mut reader = Cursor::new(input);
        let mut output = Vec::new();
        process_stream(&mut reader, &mut output, &[subst]).unwrap();
        assert_eq!(output, b"line 1\r\nline 2 with bar\r\nline 3\r\n");
    }
}
