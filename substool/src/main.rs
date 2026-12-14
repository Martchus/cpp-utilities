use clap::Parser;
use std::io;
use substool::{Cli, run};

fn main() {
    let cli = Cli::parse();
    std::process::exit(run(cli, &mut io::stdout().lock(), &mut io::stdin().lock()));
}
