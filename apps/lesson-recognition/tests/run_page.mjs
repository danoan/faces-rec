//Answers questions with the program that the page loads: node run_page.mjs PYODIDE_FOLDER PROGRAM_JS < questions.json > answers.json
import {readFileSync} from "node:fs";
import {createRequire} from "node:module";

const [folder,program] = process.argv.slice(2);
const questions = JSON.parse(readFileSync(0,"utf-8"));		//Before Python takes the input for itself
const {loadPyodide} = createRequire(import.meta.url)(folder+"/pyodide.js");
const python = await loadPyodide({indexURL:folder+"/",packages:["numpy","pillow"],stdout:() => {},checkIntegrity:true});
const PROGRAM = new Function(readFileSync(program,"utf-8")+"return PROGRAM;")();
python.FS.mkdir("/program");
python.FS.mkdir("/program/facerec");
for(const name in PROGRAM) python.FS.writeFile("/program/"+name,PROGRAM[name]);
python.runPython("import sys; sys.path.insert(0,'/program')");
const ask = python.pyimport("lesson").ask;
process.stdout.write(JSON.stringify(questions.map(([name,...args]) => JSON.parse(ask(name,JSON.stringify(args))))));
