//The lesson. The mathematics is in the Python code (libs/facerec, asked by apps/lesson-recognition/lesson.py), that runs with Pyodide: here there are
//only drawings and buttons. PROGRAM and CODE come from program.js, made by apps/lesson-recognition/page_files.py
"use strict";

const $ = id => document.getElementById(id);
const css = name => getComputedStyle(document.documentElement).getPropertyValue(name).trim();
const clamp = (v,min,max) => Math.max(min,Math.min(max,v));
const plural = (n,word) => `${n} ${word}${n===1 ? "" : "s"}`;
const signed = (v,digits) => (v<0 ? "−" : "")+Math.abs(v).toFixed(digits);
const percent = v => v<0.01 ? "less than 1%" : Math.round(100*v)+"%";
const pick = list => list[Math.floor(Math.random()*list.length)];
const SIDE = 32;

let python;		//The function ask of lesson.py
let detector;	//The C++ code
let data;		//What start() answers
const ask = (name,...args) => JSON.parse(python(name,JSON.stringify(args)));

/* ---------- Drawing ---------- */

//pixels: grey levels of a square picture
function greyCanvas(pixels){
	const side = Math.sqrt(pixels.length), canvas = document.createElement("canvas"), image = new ImageData(side,side);
	canvas.width = canvas.height = side;
	pixels.forEach((v,i) => { image.data[4*i] = image.data[4*i+1] = image.data[4*i+2] = v; image.data[4*i+3] = 255; });
	canvas.getContext("2d").putImageData(image,0,0);
	return canvas;
}
function show(canvas,pixels){
	const c = canvas.getContext("2d");
	c.imageSmoothingEnabled = false;
	c.drawImage(greyCanvas(pixels),0,0,canvas.width,canvas.height);
	return c;
}

const SVG = "http://www.w3.org/2000/svg";
function svg(name,attributes,text){
	const e = document.createElementNS(SVG,name);
	for(const k in attributes) e.setAttribute(k,attributes[k]);
	if(text!==undefined) e.textContent = text;
	return e;
}
function element(name,className,...content){
	const e = document.createElement(name);
	if(className) e.className = className;
	e.append(...content);
	return e;
}

//move(e) while the pointer is down
function drag(target,move){
	target.addEventListener("pointerdown",e => {
		if(e.button) return;
		target.setPointerCapture(e.pointerId);
		move(e);
		target.addEventListener("pointermove",move);
		const stop = () => target.removeEventListener("pointermove",move);
		target.addEventListener("pointerup",stop,{once:true});
		target.addEventListener("pointercancel",stop,{once:true});
	});
}

//At most once for each frame of the screen, for the sliders
function calm(draw){
	let waiting = false;
	return () => {
		if(waiting) return;
		waiting = true;
		requestAnimationFrame(() => { waiting = false; draw(); });
	};
}

const personOf = i => Math.floor(i/data.photos);
function anotherPerson(from,to,not){
	let p;
	do p = from+Math.floor(Math.random()*(to-from)); while(p===not);
	return p;
}

/* ---------- 1. Compare the pixels ---------- */

function pixelsLesson(){
	let first = 0, other = 5;
	const drawAll = calm(() => {
		const which = $("p-even").checked ? "face" : "photo";
		const a = ask("draw",first,0,0,1)[which], b = ask("draw",first,1,+$("p-side").value,+$("p-power").value)[which], c = ask("draw",other,1,0,1)[which];
		show($("p-first"),a);
		show($("p-same"),b);
		show($("p-other"),c);
		$("p-first-name").textContent = $("p-same-name").textContent = data.names[first];
		$("p-other-name").textContent = data.names[other];
		const same = ask("difference",a,b), another = ask("difference",a,c);
		$("p-same-value").textContent = same.toFixed(1);
		$("p-other-value").textContent = another.toFixed(1);
		$("p-score").innerHTML = same<another ? '<span class="yes">✓</span> The same person is more alike: it would work.' : '<span class="no">✗</span> Somebody else is more alike: it would give the wrong name!';
	});
	$("p-power").oninput = $("p-side").oninput = $("p-even").onchange = drawAll;
	$("p-people").onclick = () => {
		first = anotherPerson(0,data.known,first);
		other = anotherPerson(0,data.known,first);
		drawAll();
	};
	drawAll();
}

/* ---------- 2. The average ---------- */

function averageLesson(){
	//One photo of each person, then the second of each one...
	const order = Array.from({length:data.faces.length},(_,i) => (i%data.known)*data.photos+Math.floor(i/data.known));
	const tiles = order.map(i => { const c = greyCanvas(data.faces[i]); $("a-faces").append(c); return c; });
	const draw = calm(() => {
		const n = +$("a-count").value;
		show($("a-average"),ask("average",n));
		$("a-readout").textContent = n===1 ? "One face: "+data.names[personOf(order[0])] : `The average of ${n} faces`;
		tiles.forEach((t,i) => t.classList.toggle("off",i>=n));
	});
	$("a-count").oninput = draw;
	draw();

	let now = -1;
	function next(){
		let i;
		do i = Math.floor(Math.random()*data.faces.length); while(personOf(i)===personOf(now));
		now = i;
		show($("a-face"),data.faces[i]);
		$("a-face-name").textContent = data.names[personOf(i)];
		show($("a-special"),ask("minus_average",data.faces[i]));
	}
	show($("a-all"),ask("average",data.faces.length));
	$("a-next").onclick = next;
	next();
}

/* ---------- 3. The best direction ---------- */

function directionLesson(){
	const plot = $("d-plot"), W = 520, H = 520, LEFT = 44, TOP = 12, SIZE = 460;
	const {points,mean,angle:best,places} = ask("two_pixels");
	const X = v => LEFT+(v+14)/283*SIZE, Y = v => TOP+SIZE-(v+14)/283*SIZE;		//With some room around 0 and 255
	let angle = +$("d-angle").value, chosen = null, turning = null;
	plot.setAttribute("viewBox",`0 0 ${W} ${H}`);

	function face(i){
		chosen = i;
		const c = show($("d-face"),data.faces[i]), cell = 96/SIDE;
		c.lineWidth = 3;
		c.strokeStyle = css("--handle");
		places.forEach(([row,column]) => c.strokeRect(column*cell-1.5,row*cell-1.5,cell+3,cell+3));
		$("d-readout").textContent = `${data.names[personOf(i)]}. Left cheek: ${points[i][0]}. Right cheek: ${points[i][1]}.`;
	}

	function draw(){
		$("d-angle").value = angle;
		const ux = Math.cos(angle*Math.PI/180), uy = Math.sin(angle*Math.PI/180), parts = [];
		parts.push(svg("rect",{x:LEFT,y:TOP,width:SIZE,height:SIZE,fill:"none",stroke:css("--line")}));
		parts.push(svg("text",{x:LEFT+SIZE/2,y:H-8,"text-anchor":"middle"},"left cheek: dark ◀  ▶ light"));
		parts.push(svg("text",{x:0,y:0,"text-anchor":"middle",transform:`translate(22 ${TOP+SIZE/2}) rotate(-90)`},"right cheek: dark ◀  ▶ light"));
		const clip = svg("clipPath",{id:"d-clip"});
		clip.append(svg("rect",{x:LEFT,y:TOP,width:SIZE,height:SIZE}));
		const inside = svg("g",{"clip-path":"url(#d-clip)"});
		inside.append(svg("line",{x1:X(mean[0]-400*ux),y1:Y(mean[1]-400*uy),x2:X(mean[0]+400*ux),y2:Y(mean[1]+400*uy),stroke:css("--text"),"stroke-width":3}));
		points.forEach(([a,b]) => {
			const along = (a-mean[0])*ux+(b-mean[1])*uy, fx = X(mean[0]+along*ux), fy = Y(mean[1]+along*uy);
			inside.append(svg("line",{x1:X(a),y1:Y(b),x2:fx,y2:fy,stroke:css("--soft"),"stroke-opacity":.45}),svg("circle",{cx:fx,cy:fy,r:4,fill:css("--second")}));
		});
		points.forEach(([a,b],i) => {
			const dot = svg("circle",{cx:X(a),cy:Y(b),r:i===chosen ? 10 : 7,fill:css("--series"),stroke:i===chosen ? css("--handle") : css("--surface"),"stroke-width":i===chosen ? 4 : 1.5});
			dot.append(svg("title",{},data.names[personOf(i)]));
			inside.append(dot);
		});
		parts.push(clip,inside);
		plot.replaceChildren(...parts);
		const {spread,most} = ask("spread",angle);
		$("d-score").textContent = `Spread along the line: ${spread.toFixed(0)}`;
		$("d-meter").style.width = 100*spread/most+"%";
	}

	const at = e => { const r = plot.getBoundingClientRect(); return {x:(e.clientX-r.left)*W/r.width,y:(e.clientY-r.top)*H/r.height}; };
	const turn = to => { cancelAnimationFrame(turning); $("d-note").textContent = ""; angle = to; draw(); };
	plot.addEventListener("pointermove",e => {
		const p = at(e), distances = points.map(([a,b]) => Math.hypot(X(a)-p.x,Y(b)-p.y)), i = distances.indexOf(Math.min(...distances));
		if(!e.buttons && distances[i]<20 && i!==chosen){ face(i); draw(); }
	});
	drag(plot,e => {
		const p = at(e), dx = p.x-X(mean[0]), dy = Y(mean[1])-p.y;
		if(Math.hypot(dx,dy)>12) turn((Math.atan2(dy,dx)*180/Math.PI+360)%180);
	});
	$("d-angle").oninput = () => turn(+$("d-angle").value);
	$("d-best").onclick = () => {
		cancelAnimationFrame(turning);
		const from = angle, by = ((best-from+270)%180)-90, start = performance.now(), time = matchMedia("(prefers-reduced-motion:reduce)").matches ? 1 : 700;
		(function step(now){
			const t = clamp((now-start)/time,0,1);
			angle = (from+by*t*(2-t)+180)%180;
			if(t===1) angle = best;
			draw();
			if(t<1) turning = requestAnimationFrame(step);
			else $("d-note").textContent = "This is the direction where the faces are the most spread. No other line has a larger number.";
		})(start);
	};
	face(0);
	draw();
}

/* ---------- 4. Eigenfaces ---------- */

const SLIDERS = 6;
function eigenfacesLesson(){
	const found = ask("eigenfaces");
	found.slice(0,10).forEach((e,i) => $("e-gallery").append(element("div","tile",greyCanvas(e.face),element("b","",`${i+1}`),element("div","",percent(e.share)))));

	const inputs = found.slice(0,SLIDERS).map((e,i) => {
		const input = document.createElement("input"), output = document.createElement("output");
		Object.assign(input,{type:"range",min:-3,max:3,step:0.1,value:0,ariaLabel:`How much of the eigenface ${i+1}`});
		$("e-sliders").append(element("label","",greyCanvas(e.face),input,output));
		input.oninput = draw;
		input.output = output;
		return input;
	});
	const drawNow = calm(() => {
		inputs.forEach(i => i.output.textContent = signed(+i.value,1));
		show($("e-face"),ask("mix",inputs.map(i => +i.value)));
	});
	function draw(){ drawNow(); }
	$("e-zero").onclick = () => { inputs.forEach(i => i.value = 0); draw(); };
	$("e-random").onclick = () => { inputs.forEach(i => i.value = (Math.random()+Math.random()-1)*2.5); draw(); };
	draw();
}

/* ---------- 5. Few numbers ---------- */

//Drawings of things without a face, from the other lesson
function drawThing(){
	const at = detector._lesson_draw_other(1+Math.floor(Math.random()*1e9),SIDE);
	return Array.from(detector.HEAPU8.subarray(at,at+SIDE*SIDE));
}

function rebuildLesson(){
	const slider = $("b-count");
	let face, person = null;
	slider.max = data.used;
	const draw = calm(() => {
		const n = +slider.value, {face:made,difference} = ask("rebuild",face,n);
		show($("b-face"),face);
		show($("b-made"),made);
		$("b-made-name").textContent = n ? `made with ${plural(n,"number")}` : "the average only";
		$("b-score").textContent = `${SIDE*SIDE} pixels → ${plural(n,"number")}. Each pixel is wrong by ${difference.toFixed(0)}, on average`;
	});
	function use(pixels,name){
		face = pixels;
		$("b-name").textContent = name;
		draw();
	}
	function somebody(from,to,what){
		person = anotherPerson(from,to,person);
		use(ask("draw",person,pick(data.new)).face,`${data.names[person]}, ${what}`);
	}
	slider.oninput = draw;
	$("b-known").onclick = () => somebody(0,data.known,"a new photo");
	$("b-stranger").onclick = () => somebody(data.known,data.names.length,"a stranger");
	$("b-thing").onclick = () => use(drawThing(),"not a face");
	slider.value = 3;
	person = 0;
	use(ask("draw",0,data.new[0]).face,`${data.names[0]}, a new photo`);
}

/* ---------- 6. Who is it? ---------- */

function compareLesson(){
	let person = null;
	function numbers(a,b){
		const H = 170, W = $("c-numbers").clientWidth<600 ? 480 : 900, step = W/a.length, most = Math.max(...a.map(Math.abs),...b.map(Math.abs)), y = v => H/2-v/most*(H/2-6);
		const parts = [svg("line",{x1:0,x2:W,y1:H/2,y2:H/2,stroke:css("--soft")})];
		[[a,"--series",0.12],[b,"--second",0.5]].forEach(([values,color,place]) => values.forEach((v,i) => {
			const bar = svg("rect",{x:(i+place)*step,y:Math.min(y(v),H/2),width:step*0.34,height:Math.max(1,Math.abs(y(v)-H/2)),fill:css(color)});
			bar.append(svg("title",{},`Number ${i+1}: ${signed(v,2)}`));
			parts.push(bar);
		}));
		$("c-numbers").setAttribute("viewBox",`0 0 ${W} ${H}`);
		$("c-numbers").replaceChildren(...parts);
	}
	function next(){
		person = anotherPerson(0,data.known,person);
		const face = ask("draw",person,200+Math.floor(Math.random()*1e6)).face, answer = ask("identify",face);
		const closest = answer.distances.indexOf(Math.min(...answer.distances)), right = answer.closest===data.names[person];
		show($("c-face"),face);
		show($("c-closest"),data.faces[closest]);
		$("c-name").textContent = `the new photo: ${data.names[person]}`;
		$("c-closest-name").textContent = `the closest that we have: ${answer.closest}`;
		$("c-score").innerHTML = right ? '<span class="yes">✓</span> Right' : '<span class="no">✗</span> Wrong';
		$("c-score").append(`. The distance is ${answer.distance.toFixed(2)}`);
		$("c-ranking").replaceChildren(...answer.ranking.slice(0,7).map(([name,distance],i) => {
			const fill = element("span","fill");
			fill.style.width = distance/2*100+"%";
			return element("div","line"+(i ? "" : " first"),element("span","",name),element("span","track",fill,distance.toFixed(2)));
		}));
		last = [answer.numbers,ask("identify",data.faces[closest]).numbers];
		numbers(...last);
	}
	let last;
	$("c-new").onclick = next;
	addEventListener("resize",calm(() => numbers(...last)));
	next();

	const ways = ask("ways");
	for(const way of ["pixels","plain","program"]) $("c-"+way).textContent = `${ways[way]} of ${ways.photos}`;
}

/* ---------- 7. Strangers ---------- */

function strangersLesson(){
	const plot = $("s-plot"), slider = $("s-line"), H = 430, T = 27, MIDDLE = 225, MIN = 0.3, MAX = 1.3;
	const tests = ask("tests").map(t => ({...t,known:t.person<data.known,url:greyCanvas(t.face).toDataURL()}));
	const known = tests.filter(t => t.known), strangers = tests.filter(t => !t.known);
	let W, line = +slider.value;
	const X = v => 20+(W-40)*(clamp(v,MIN,MAX)-MIN)/(MAX-MIN);

	function draw(){
		W = plot.clientWidth<600 ? 430 : 900;
		plot.setAttribute("viewBox",`0 0 ${W} ${H}`);
		slider.value = line;
		const at = X(line), parts = [svg("rect",{x:0,y:0,width:at,height:H-24,fill:css("--wash")}),svg("line",{x1:0,x2:W,y1:MIDDLE,y2:MIDDLE,stroke:css("--line")})];
		for(const group of [known,strangers]){
			const columns = {}, up = group===known;
			const placed = [...group].sort((a,b) => a.distance-b.distance).map(t => {
				const column = Math.floor(X(t.distance)/T);
				return [t,columns[column] = (columns[column] ?? -1)+1];
			});
			const step = Math.min(T+1,((up ? MIDDLE-30 : H-24-MIDDLE)-T-6)/Math.max(1,...Object.values(columns)));
			for(const [t,level] of placed){
				const x = clamp(X(t.distance)-T/2,0,W-T), y = up ? MIDDLE-4-T-level*step : MIDDLE+4+level*step, named = t.distance<=line;
				const wrong = up ? !(named && t.right) : named, g = svg("g",{});
				g.append(svg("image",{href:t.url,x,y,width:T,height:T}));
				if(wrong) g.append(svg("rect",{x:x+1,y:y+1,width:T-2,height:T-2,fill:"none",stroke:"#d63a3b","stroke-width":3}));
				g.append(svg("title",{},`${data.names[t.person]}${up ? "" : ", a stranger"}. The closest is ${t.closest}, at ${t.distance.toFixed(2)}. The program says: ${named ? t.closest : "unknown"}${wrong ? " (wrong)" : ""}`));
				parts.push(g);
			}
		}
		parts.push(svg("text",{x:8,y:18,class:"strong"},"The 12 people"),svg("text",{x:8,y:H-34,class:"strong"},"Strangers"));
		parts.push(svg("line",{x1:at,x2:at,y1:0,y2:H-24,stroke:css("--text"),"stroke-width":3}),svg("circle",{cx:at,cy:MIDDLE,r:9,fill:css("--text"),stroke:css("--surface"),"stroke-width":2}));
		parts.push(svg("text",{x:clamp(at,60,W-60),y:H-6,"text-anchor":"middle",class:"strong"},"line: "+line.toFixed(2)));
		if(at>190) parts.push(svg("text",{x:at-65,y:H-6,"text-anchor":"end"},"◀ says a name"));
		if(at<W-190) parts.push(svg("text",{x:at+65,y:H-6},"“unknown” ▶"));
		plot.replaceChildren(...parts);

		const named = known.filter(t => t.distance<=line), right = named.filter(t => t.right).length;
		$("s-score").textContent = `Of ${known.length} photos of people it knows: ${right} named right, ${named.length-right} with a wrong name, ${known.length-named.length} “unknown”. Of ${strangers.length} of strangers: ${strangers.filter(t => t.distance>line).length} refused`;
	}
	const go = (to,note) => { line = to; if(note) $("s-note").textContent = note; draw(); };
	drag(plot,e => {
		const r = plot.getBoundingClientRect();
		go(clamp(MIN+((e.clientX-r.left)/r.width*W-20)/(W-40)*(MAX-MIN),MIN,MAX));
	});
	slider.oninput = () => go(+slider.value);
	$("s-best").onclick = () => go(ask("best_threshold"),"The best line for these 100 photos, if naming the known people and refusing the strangers have the same importance.");
	$("s-program").onclick = () => go(data.threshold,"The line that the program chose, only with the 60 photos that it had. It could not see these new ones, so it is not the best for them.");
	addEventListener("resize",calm(draw));
	draw();
}

/* ---------- 8. Real photos ---------- */

function yoursLesson(){
	const canvas = $("y-canvas"), video = document.createElement("video"), scratch = document.createElement("canvas");
	const taught = [];		//{name, face}
	//The same as in apps/faces/faces/photos.py
	const MIN_WINDOWS = 3, SMALLEST_FACE = 0.05, MAX_SECOND_FACE = 0.25;
	const support = f => f.windows*f.size;
	let picture = false, faces = [], ready = null, stream = null;
	video.muted = true;
	video.playsInline = true;
	if(detector._lesson_load(1,detector.stringToNewUTF8("/faces"))<1) throw new Error("the detector is missing");

	//Draws the photo in the canvas to, and finds the faces: pixels of each one, prepared by the program
	function look(source,width,height,side,to){
		const scale = Math.min(1,side/Math.max(width,height));
		to.width = Math.max(1,Math.round(width*scale));
		to.height = Math.max(1,Math.round(height*scale));
		const c = to.getContext("2d",{willReadFrequently:true});
		c.drawImage(source,0,0,to.width,to.height);
		const rgb = c.getImageData(0,0,to.width,to.height).data, grey = new Uint8Array(to.width*to.height);
		for(let i=0;i<grey.length;i++) grey[i] = Math.round(0.299*rgb[4*i]+0.587*rgb[4*i+1]+0.114*rgb[4*i+2]);

		detector.HEAPU8.set(grey,detector._lesson_pixels(to.width,to.height));
		detector._lesson_use();
		const n = detector._lesson_find(1,Math.floor(Math.min(to.width,to.height)*SMALLEST_FACE),0), at = detector._lesson_out()/8, found = [];
		const values = Array.from(detector.HEAPF64.subarray(at,at+n));
		for(let i=0;i<n;i+=4){
			const [x,y,size,windows] = values.slice(i,i+4);
			if(windows<MIN_WINDOWS) continue;
			const part = [];
			for(let row=y;row<Math.min(y+size,to.height);row++) part.push(...grey.subarray(row*to.width+x,row*to.width+Math.min(x+size,to.width)));
			found.push({x,y,size,windows,face:ask("cut",part,Math.min(size,to.width-x))});
		}
		return found.sort((a,b) => support(b)-support(a));		//The main one first
	}

	function draw(){
		const c = canvas.getContext("2d"), line = Math.max(2,canvas.width/250), text = Math.max(15,Math.round(canvas.width/32));
		const answers = ready && faces.length ? ask("who",faces.map(f => f.face)) : [];
		faces.forEach(({x,y,size},i) => {
			for(const [width,color] of [[line+3,"rgba(0,0,0,.6)"],[line,i===0 ? "#ffc400" : "#45e070"]]){
				c.lineWidth = width;
				c.strokeStyle = color;
				c.strokeRect(x,y,size,size);
			}
			if(!answers[i]) return;
			const label = answers[i].name ?? "unknown";
			c.font = `600 ${text}px system-ui,sans-serif`;
			c.textBaseline = "top";
			const width = c.measureText(label).width+12, left = clamp(x,0,Math.max(0,canvas.width-width)), top = Math.min(y+size+2,canvas.height-text-8);
			c.fillStyle = "rgba(0,0,0,.8)";
			c.fillRect(left,top,width,text+8);
			c.fillStyle = "#fff";
			c.fillText(label,left+6,top+4);
		});
		$("y-teach").disabled = !faces.length;
		if(!picture) return;
		$("y-score").textContent = !faces.length ? "No face was found. Try one that looks at the camera, with good light."
			: answers.length ? answers.map(a => a.name ? `${a.name} (distance ${a.distance.toFixed(2)})` : `Unknown (the closest is ${a.closest}, at ${a.distance.toFixed(2)})`).join(" · ")
			: faces.length===1 ? "One face found. Who is it?" : `${faces.length} faces found. The one in yellow is the one that you can teach`;
	}

	let still = null;		//The photo without the rectangles, to draw them again
	function photo(bitmap){
		faces = look(bitmap,bitmap.width,bitmap.height,900,canvas);
		still = bitmap;
		picture = true;
		draw();
	}
	const again = () => { if(still){ canvas.getContext("2d").drawImage(still,0,0,canvas.width,canvas.height); draw(); } };

	function learn(){
		const people = new Map();
		taught.forEach(t => people.set(t.name,[...(people.get(t.name) ?? []),t]));
		$("y-people").replaceChildren(...[...people].map(([name,list]) => {
			const tiles = list.map(t => {
				const b = element("button","tile",greyCanvas(t.face));
				b.title = b.ariaLabel = `Forget this photo of ${name}`;
				b.onclick = () => { taught.splice(taught.indexOf(t),1); learn(); };
				return b;
			});
			return element("div","person",element("p","",element("b","",name),plural(list.length,"photo")),element("div","tiles",...tiles));
		}));

		ready = null;
		$("y-inside").hidden = true;
		if(!taught.length) $("y-note").textContent = "";
		else if(people.size<2) $("y-note").textContent = "Now teach another person: with only one, there is nobody to compare with.";
		else{
			const made = ask("learn",taught.map(t => t.face),taught.map(t => t.name));
			if(made.error) $("y-note").textContent = "It still can't learn. "+(made.error.includes("too few") ? "Teach at least two photos of each person." : made.error+".");
			else{
				ready = made;
				$("y-note").textContent = `It knows ${people.size} people, with ${made.used} eigenface${made.used===1 ? "" : "s"}. Above a distance of ${made.threshold.toFixed(2)}, it says “unknown”. Press on a face to forget it.`;
				$("y-inside").hidden = false;
				$("y-eigenfaces").replaceChildren(element("div","tile",greyCanvas(made.average),"average"),...made.eigenfaces.map((e,i) => element("div","tile",greyCanvas(e),String(i+1))));
				$("y-expected").textContent = made.known===null ? "There are too few photos to know how well it will work. Teach more of each person."
					: `Hiding some of your photos to test, it named right ${Math.round(100*made.known)}% of the people that it knew, and refused ${Math.round(100*made.unknown)}% of the strangers. With few photos, this is only a rough idea.`;
			}
		}
		again();
	}

	function name(){
		const n = $("y-name").value.trim();
		if(!n){ $("y-note").textContent = "First write the name."; $("y-name").focus(); }
		return n;
	}
	$("y-teach").onclick = () => {
		const n = name();
		if(!n || !faces.length) return;
		taught.push({name:n,face:faces[0].face});
		learn();
	};
	$("y-name").onkeydown = e => { if(e.key==="Enter" && faces.length) $("y-teach").click(); };

	function stop(){
		if(stream) stream.getTracks().forEach(t => t.stop());
		stream = null;
		$("y-camera").textContent = "Use the camera";
	}
	$("y-file").onchange = async e => {
		const file = e.target.files[0];
		if(!file) return;
		stop();
		try{
			photo(await createImageBitmap(file));
		}catch(error){
			$("y-score").textContent = "This file could not be opened as a photo.";
		}
		e.target.value = "";
	};
	$("y-many").onchange = async e => {
		const files = [...e.target.files], n = files.length && name(), lost = [];
		if(n) for(const file of files){
			$("y-note").textContent = `Looking at ${file.name}…`;
			await new Promise(done => setTimeout(done));		//So that it is seen
			try{
				const bitmap = await createImageBitmap(file), found = look(bitmap,bitmap.width,bitmap.height,900,scratch);
				if(!found.length) lost.push(`${file.name} (no face)`);
				else if(found.length>1 && support(found[1])>MAX_SECOND_FACE*support(found[0])) lost.push(`${file.name} (more than one face)`);
				else taught.push({name:n,face:found[0].face});
			}catch(error){
				lost.push(`${file.name} (not a photo)`);
			}
		}
		e.target.value = "";
		if(!n) return;
		learn();
		if(lost.length) $("y-note").textContent += " Not used: "+lost.join(", ")+".";
	};

	function frame(){
		if(!stream) return;
		if(video.videoWidth){
			still = null;
			faces = look(video,video.videoWidth,video.videoHeight,480,canvas);
			picture = true;
			draw();
		}
		setTimeout(() => requestAnimationFrame(frame),30);
	}
	$("y-camera").onclick = async () => {
		if(stream) return stop();
		try{
			stream = await navigator.mediaDevices.getUserMedia({video:{width:640,facingMode:"user"}});
			video.srcObject = stream;
			await video.play();
			$("y-camera").textContent = "Stop the camera";
			frame();
		}catch(error){
			stop();
			$("y-score").textContent = "The camera could not be used. The browser may be asking for permission, or have it blocked for this page.";
		}
	};
}

/* ---------- The page ---------- */

function frame(){
	const sections = [...document.querySelectorAll("main section")];
	sections.forEach((s,i) => {
		const a = element("a","",element("b","",String(i+1)),s.dataset.title);
		a.href = "#"+s.id;
		$("steps").append(element("li","",a));
	});
	const links = [...$("steps").querySelectorAll("a")];
	function current(){
		const now = sections.reduce((best,s,i) => s.getBoundingClientRect().top<innerHeight*0.4 ? i : best,0);
		if(links[now].hasAttribute("aria-current")) return;
		links.forEach((a,i) => i===now ? a.setAttribute("aria-current","step") : a.removeAttribute("aria-current"));
		const box = $("steps"), a = links[now];
		box.scrollLeft = a.offsetLeft-box.offsetLeft-box.clientWidth/2+a.clientWidth/2;
	}
	addEventListener("scroll",current,{passive:true});
	current();

	for(const div of document.querySelectorAll("[data-code]")){
		const details = element("details","",element("summary","","See the code"),...div.childNodes);
		for(const piece of CODE[div.dataset.code]) details.append(element("p","where",`${piece.file}, line ${piece.line}`),element("pre","",element("code","",piece.text)));
		div.replaceWith(details);
	}
}

const says = text => { $("loading-text").textContent = text; return new Promise(done => setTimeout(done,20)); };		//Time to be drawn

async function begin(){
	await says("Getting Python for this page: about 10 MB, only the first time. You can already read.");
	const [py,cpp] = await Promise.all([loadPyodide({indexURL:"pyodide/",packages:["numpy","pillow"],stdout:() => {}}),createLesson()]);
	detector = cpp;
	await says("Starting the program…");
	py.FS.mkdirTree("/program/facerec");
	for(const name in PROGRAM) py.FS.writeFile("/program/"+name,PROGRAM[name]);
	py.runPython("import sys; sys.path.insert(0,'/program')");
	python = py.pyimport("lesson").ask;
	data = ask("start");
	for(const lesson of [pixelsLesson,averageLesson,directionLesson,eigenfacesLesson,rebuildLesson,compareLesson,strangersLesson,yoursLesson]){
		lesson();
		await says("Starting the program…");
	}
	$("loading").hidden = true;
	$("main").inert = false;
	matchMedia("(prefers-color-scheme:dark)").addEventListener("change",() => location.reload());
	document.documentElement.dataset.ready = "yes";
}

frame();
begin().catch(error => {
	$("loading").hidden = true;
	$("problem").hidden = false;
	$("problem").textContent = "The lesson could not start in this browser: "+error.message;
	console.error(error);
});
