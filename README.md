# Kagarigo (篝語) - A custom compiler  

This is a simple compiler that is supposed to emulate the Japanese language into code.  
It also has a custom error handling to help the user in case anything goes wrong.  

## Basic set up

This uses the Linux file system, so Windows users must use WSL and run the code there.  
In addition, This uses the GNU assembler (AT&T syntax | 64-bit).

### Installing necessities
#### Debian + WSL

```bash
sudo apt update
sudo apt install -y build-essential gdb
```

`build-essential` provides `gcc`, `as`, `ld`, and libc.

#### Arch Linux

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel gdb
```

`base-devel` provides `gcc`, `binutils` (`as`, `ld`), `make`, and related tools. glibc is already part of a standard Arch install.

#### Red Hat

```bash
sudo dnf groupinstall -y "Development Tools"
sudo dnf install -y gdb glibc-devel
```

---

#### Basic Check

```bash
gcc --version
as --version
ld --version
```

---

## Build and run

Running the C code to make the `.asm` files
```bash
gcc main.c -o main
./main
```

Running your `.asm` file
```bash
gcc -x assembler output/FILENAME.asm -o output/FILENAME
./output/FILENAME
```

The `-x assembler` flag is required because gcc doesn't recognize the `.asm` extension. Without it you get `file format not recognized; treating as linker script`. If you rename the file to `test.s`, plain `gcc test.s -o test` works.

---

## Syntax
### Variable Pattern
```
Keyword の VariableName が/は Value です/だ
```

### Print Pattern
For only 1 argument to print:
```
話(print keyword) や Value する
```

For Any amount of arguments:
```
話(print keyword) し Value し value する
```

### Return Pattern
```
返する OR 返 や ExitCode する
```
### Keywords

`号` : Float  
`文` : String  
`字` : Char  
`状` : Bool  

`実` : True  
`偽` : False  

### Remaining Character Meanings  

Several characters have the same meaning to say consistent with Japanese  
  
`です` : Semi colon for variables  
`だ` :   Semi colon for variables  
`する` : Semi colon for return and print  
`が` : `=`  
`は` : `=`  
`返` : Return  
`の` : `=` between the keyword and variable name  
`や` : Single argument assigner  
`し` : Multiple argument assigner  
