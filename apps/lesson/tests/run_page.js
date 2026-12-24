//Answers calls with docs/lesson/lesson.js, the file that the page uses: node run_page.js lesson.js < calls.json > answers.json
const fs = require("fs");
const createLesson = require(process.argv[2]);

createLesson().then(m => {
	const answers = JSON.parse(fs.readFileSync(0,"utf-8")).map(([name,...args]) => {
		if(name==="use"){		//width, height, pixels
			m.HEAPU8.set(args[2],m._lesson_pixels(args[0],args[1]));
			m._lesson_use();
			return null;
		}
		if(name.startsWith("lesson_draw") || name==="lesson_training_image"){
			const at = m["_"+name](...args);
			const size = {lesson_draw_picture:args[1]*args[2],lesson_training_image:24*24}[name] || args[1]*args[1];
			return Array.from(m.HEAPU8.subarray(at,at+size));
		}
		const r = m["_"+name](...args.map(a => typeof a==="string" ? m.stringToNewUTF8(a) : a));
		if(["lesson_sum","lesson_slow_sum","lesson_repeat","lesson_load","lesson_save","lesson_rounds","lesson_training"].includes(name)) return r;
		const out = m._lesson_out()/8;
		return Array.from(m.HEAPF64.subarray(out,out+r));
	});
	process.stdout.write(JSON.stringify(answers));
});
