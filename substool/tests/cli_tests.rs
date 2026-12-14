use std::io::Write;
use std::process::{Command, Stdio};

#[test]
fn test_cli_stdin_stdout() {
    let mut child = Command::new(env!("CARGO_BIN_EXE_substool"))
        .arg("-p")
        .arg("-e")
        .arg("s|foo|bar|g;")
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .spawn()
        .expect("Failed to spawn child");

    child
        .stdin
        .as_mut()
        .unwrap()
        .write_all(b"hello foo world\nanother foo line\n")
        .unwrap();

    let output = child.wait_with_output().expect("Failed to wait on child");
    assert!(output.status.success());
    assert_eq!(
        String::from_utf8_lossy(&output.stdout),
        "hello bar world\nanother bar line\n"
    );
}

#[test]
fn test_cli_file_input() {
    let temp_dir = std::env::temp_dir().join(format!("substool_test_{}", std::process::id()));
    std::fs::create_dir_all(&temp_dir).unwrap();
    let file_path = temp_dir.join("input.txt");
    std::fs::write(
        &file_path,
        "import QtQuick.Controls.Material\ncolor: Material.accent\nMaterial.accent: red\n",
    )
    .unwrap();

    let output = Command::new(env!("CARGO_BIN_EXE_substool"))
        .arg("-p")
        .arg("-e")
        .arg("s|QtQuick.Controls.Material|QtQuick.Controls.Basic|g;")
        .arg("-e")
        .arg("s|Material.accent(?!\\:)|palette.accent|g;")
        .arg("-e")
        .arg("s|.*Material\\..*||g;")
        .arg(&file_path)
        .output()
        .expect("Failed to execute command");

    let _ = std::fs::remove_dir_all(&temp_dir);

    assert!(output.status.success());
    assert_eq!(
        String::from_utf8_lossy(&output.stdout),
        "import QtQuick.Controls.Basic\ncolor: palette.accent\n\n"
    );
}

#[test]
fn test_cli_invalid_expression() {
    let output = Command::new(env!("CARGO_BIN_EXE_substool"))
        .arg("-e")
        .arg("invalid_syntax")
        .output()
        .expect("Failed to execute command");

    assert!(!output.status.success());
}
