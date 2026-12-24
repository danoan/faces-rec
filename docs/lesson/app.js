//The lesson. The mathematics is in the C++ code (apps/lesson/cpp/lesson.h), compiled in lesson.js: here there are only drawings and buttons
"use strict";

const $ = id => document.getElementById(id);
const SIDE = 24;
const css = name => getComputedStyle(document.documentElement).getPropertyValue(name).trim();
const percent = v => { const p = 100*v; return (p>0 && p<1 ? p.toFixed(1) : p>99 && p<100 ? p.toFixed(1) : Math.round(p))+"%"; };
const many = n => n.toLocaleString("en-US");
const plural = (n,word) => many(n)+" "+word+(n===1 ? "" : "s");
const signed = (v,digits) => (v<0 ? "−" : "")+Math.abs(v).toFixed(digits);

let m;		//The C++ code

//Answers of more than one number
function ask(name,...args){
	const n = m["_lesson_"+name](...args), at = m._lesson_out()/8;
	return Array.from(m.HEAPF64.subarray(at,at+n));
}
const rows = (values,n) => Array.from({length:values.length/n},(_,i) => values.slice(i*n,i*n+n));

//A drawing, or a training image: a copy of its pixels
function pixelsOf(name,args,width,height=width){
	const at = m["_lesson_"+name](...args);
	return {width,height,pixels:m.HEAPU8.slice(at,at+width*height)};
}
const drawFace = seed => pixelsOf("draw_face",[seed,SIDE],SIDE);
const drawOther = seed => pixelsOf("draw_other",[seed,SIDE],SIDE);

//The C++ code looks at one image at a time
function use(image){
	const at = m._lesson_pixels(image.width,image.height);
	m.HEAPU8.set(image.pixels,at);
	m._lesson_use();
}

/* ---------- Drawing ---------- */

function greyCanvas(image){
	const canvas = document.createElement("canvas");
	canvas.width = image.width;
	canvas.height = image.height;
	const data = new ImageData(image.width,image.height);
	for(let i=0;i<image.pixels.length;i++){
		data.data[4*i] = data.data[4*i+1] = data.data[4*i+2] = image.pixels[i];
		data.data[4*i+3] = 255;
	}
	canvas.getContext("2d").putImageData(data,0,0);
	return canvas;
}

function show(canvas,image){
	const c = canvas.getContext("2d");
	c.imageSmoothingEnabled = false;
	c.drawImage(greyCanvas(image),0,0,canvas.width,canvas.height);
	return c;
}

const blocksOf = {};
function blocks(f){
	const key = [f.type,f.w,f.h].join();
	return blocksOf[key] = blocksOf[key] || rows(ask("blocks",f.type,f.w,f.h),5);
}

//The pattern f on the window that starts in x,y, with cell canvas pixels for each pixel of the pattern
function drawPattern(c,f,cell,x=0,y=0,strong=0.62){
	for(const [black,bx,by,bw,bh] of blocks(f)){
		c.fillStyle = black ? `rgba(0,0,0,${strong})` : `rgba(255,255,255,${strong})`;
		c.fillRect(x+(f.x+bx)*cell,y+(f.y+by)*cell,bw*cell,bh*cell);
	}
}

function tile(image,f,size=72){
	const canvas = document.createElement("canvas");
	canvas.width = canvas.height = size;
	const c = show(canvas,image);
	if(f) drawPattern(c,f,size/SIDE);
	return canvas;
}

function patternIcon(f){
	const canvas = document.createElement("canvas");
	canvas.width = canvas.height = 48;
	const c = canvas.getContext("2d");
	c.fillStyle = "#8a8f98";
	c.fillRect(0,0,48,48);
	drawPattern(c,f,2,0,0,1);
	return canvas;
}

const feature = ([type,x,y,w,h]) => ({type,x,y,w,h});
const asArgs = f => [f.type,f.x,f.y,f.w,f.h];

//Where the pointer is, in pixels of the canvas
function pointer(canvas,e){
	const r = canvas.getBoundingClientRect();
	return {x:(e.clientX-r.left)*canvas.width/r.width,y:(e.clientY-r.top)*canvas.height/r.height};
}
const clamp = (v,min,max) => Math.max(min,Math.min(max,v));

//move(e,first) while the pointer is down
function drag(element,move,end){
	element.addEventListener("pointerdown",e => {
		if(e.button) return;
		element.setPointerCapture(e.pointerId);
		if(move(e,true)===false) return;
		const go = e => move(e,false);
		element.addEventListener("pointermove",go);
		const stop = () => { element.removeEventListener("pointermove",go); if(end) end(); };
		element.addEventListener("pointerup",stop,{once:true});
		element.addEventListener("pointercancel",stop,{once:true});
	});
}

const ARROWS = {ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]};
const newSeed = () => 1+Math.floor(Math.random()*1e9);

//A photo of the user, in greys and with at most side pixels. It goes nowhere: it is read here
async function readPhoto(file,side){
	const bitmap = await createImageBitmap(file);
	const scale = Math.min(1,side/Math.max(bitmap.width,bitmap.height));
	return greyFrom(bitmap,Math.max(1,Math.round(bitmap.width*scale)),Math.max(1,Math.round(bitmap.height*scale)));
}
function greyFrom(source,width,height,sx,sy,sw,sh){
	const canvas = document.createElement("canvas");
	canvas.width = width;
	canvas.height = height;
	const c = canvas.getContext("2d",{willReadFrequently:true});
	c.imageSmoothingQuality = "high";
	if(sw) c.drawImage(source,sx,sy,sw,sh,0,0,width,height);
	else c.drawImage(source,0,0,width,height);
	const data = c.getImageData(0,0,width,height).data, pixels = new Uint8Array(width*height);
	for(let i=0;i<pixels.length;i++) pixels[i] = Math.round(0.299*data[4*i]+0.587*data[4*i+1]+0.114*data[4*i+2]);
	return {width,height,pixels,canvas};
}

/* ---------- 1. A photo is numbers ---------- */

let photo;		//Of the first two lessons
const photoChanged = [];
function setPhoto(image){
	photo = image;
	photoChanged.forEach(f => f());
}

function pixelsLesson(){
	const canvas = $("p-canvas"), CELL = canvas.width/SIDE;
	let at = null;

	function draw(){
		const c = show(canvas,photo);
		if($("p-numbers").checked){
			c.font = "600 9.5px system-ui,sans-serif";
			c.textAlign = "center";
			c.textBaseline = "middle";
			photo.pixels.forEach((v,i) => {
				c.fillStyle = v<120 ? "#fff" : "#000";
				c.fillText(v,(i%SIDE+0.5)*CELL,(Math.floor(i/SIDE)+0.5)*CELL);
			});
		}
		if(at){
			c.lineWidth = 3;
			c.strokeStyle = css("--handle");
			c.strokeRect(at.x*CELL+1.5,at.y*CELL+1.5,CELL-3,CELL-3);
			const v = photo.pixels[at.y*SIDE+at.x];
			$("p-readout").textContent = `Row ${at.y+1}, column ${at.x+1}: ${v}, ${v<50 ? "almost black" : v<110 ? "dark" : v<150 ? "a middle grey" : v<210 ? "light" : "almost white"}`;
		}
	}
	const cell = e => { const p = pointer(canvas,e); return {x:clamp(Math.floor(p.x/CELL),0,SIDE-1),y:clamp(Math.floor(p.y/CELL),0,SIDE-1)}; };
	function paint(){
		photo.pixels[at.y*SIDE+at.x] = +$("p-ink").value;
		setPhoto(photo);
	}
	canvas.addEventListener("pointermove",e => { at = cell(e); draw(); });
	drag(canvas,e => { at = cell(e); paint(); });
	canvas.addEventListener("keydown",e => {
		if(ARROWS[e.key]){
			at = at ? {x:clamp(at.x+ARROWS[e.key][0],0,SIDE-1),y:clamp(at.y+ARROWS[e.key][1],0,SIDE-1)} : {x:12,y:12};
			draw();
		}else if(e.key==="Enter" && at) paint();
		else return;
		e.preventDefault();
	});
	$("p-numbers").onchange = draw;
	$("p-ink").oninput = () => $("p-ink-value").textContent = $("p-ink").value;
	$("p-face").onclick = () => setPhoto(drawFace(newSeed()));
	$("p-other").onclick = () => setPhoto(drawOther(newSeed()));
	$("p-file").onchange = async e => {
		if(!e.target.files.length) return;
		try{
			const big = await readPhoto(e.target.files[0],1200), side = Math.min(big.width,big.height);
			setPhoto(greyFrom(big.canvas,SIDE,SIDE,(big.width-side)/2,(big.height-side)/2,side,side));
		}catch(error){
			$("p-readout").textContent = "This file could not be opened as a photo.";
		}
		e.target.value = "";
	};
	photoChanged.push(draw);
}

/* ---------- 2. Patterns ---------- */

const EYES = {type:1,x:3,y:6,w:18,h:12};
const SHAPES = ["Side by side","One over the other","Three side by side","Three, one over the other","Crossed"];

function patternsLesson(){
	const canvas = $("f-canvas"), CELL = canvas.width/SIDE;
	const SMALLEST = [[2,1],[1,2],[3,1],[1,3],[2,2]];
	let f = {...EYES};
	const faces = Array.from({length:8},(_,i) => drawFace(100+i)), others = [2,3,4,7,9,12,14,18].map(drawOther);

	//The same photo with more or less light
	const lit = () => ({...photo,pixels:photo.pixels.map(v => clamp(Math.round(v*$("f-light").value/100),0,255))});

	function draw(){
		const image = lit(), c = show(canvas,image);
		drawPattern(c,f,CELL,0,0,0.5);
		c.lineWidth = 2;
		c.strokeStyle = css("--handle");
		c.strokeRect(f.x*CELL,f.y*CELL,f.w*CELL,f.h*CELL);
		c.fillStyle = css("--handle");
		c.fillRect((f.x+f.w)*CELL-9,(f.y+f.h)*CELL-9,18,18);

		use(image);
		const [black,white,contrast,value] = ask("feature",...asArgs(f),0,0,SIDE);
		$("f-black").textContent = black.toFixed(1);
		$("f-white").textContent = white.toFixed(1);
		$("f-difference").textContent = signed(black-white,1);
		$("f-contrast").textContent = contrast.toFixed(1);
		$("f-value").textContent = signed(value,2);

		for(const [id,images] of [["f-faces",faces],["f-others",others]]){
			$(id).replaceChildren(...images.map(image => {
				use(image);
				const div = document.createElement("div");
				div.className = "tile";
				div.append(tile(image,f),signed(ask("feature",...asArgs(f),0,0,SIDE)[3],2));
				return div;
			}));
		}
		[...$("f-types").children].forEach((b,i) => b.setAttribute("aria-pressed",i===f.type));
	}

	function change(x,y,w,h){
		const [min_w,min_h] = SMALLEST[f.type];
		f.w = clamp(w,min_w,SIDE);
		f.h = clamp(h,min_h,SIDE);
		f.x = clamp(x,0,SIDE-f.w);
		f.y = clamp(y,0,SIDE-f.h);
		draw();
	}

	SHAPES.forEach((name,type) => {
		const b = document.createElement("button");
		b.append(patternIcon({type,x:3,y:3,w:18,h:18}));
		b.title = name;
		b.setAttribute("aria-label",name);
		b.onclick = () => { f.type = type; change(f.x,f.y,f.w,f.h); };
		$("f-types").append(b);
	});

	let start;
	drag(canvas,(e,first) => {
		const p = pointer(canvas,e), x = p.x/CELL, y = p.y/CELL;
		if(first){
			const corner = Math.hypot(x-f.x-f.w,y-f.y-f.h)<1.6;
			if(!corner && !(x>=f.x && x<f.x+f.w && y>=f.y && y<f.y+f.h)) change(Math.round(x-f.w/2),Math.round(y-f.h/2),f.w,f.h);
			start = {x,y,corner,f:{...f}};
		}
		const dx = Math.round(x-start.x), dy = Math.round(y-start.y), s = start.f;
		if(start.corner) change(s.x,s.y,Math.min(s.w+dx,SIDE-s.x),Math.min(s.h+dy,SIDE-s.y));
		else change(s.x+dx,s.y+dy,s.w,s.h);
	});
	canvas.addEventListener("keydown",e => {
		if(!ARROWS[e.key]) return;
		const [dx,dy] = ARROWS[e.key];
		if(e.shiftKey) change(f.x,f.y,Math.min(f.w+dx,SIDE-f.x),Math.min(f.h+dy,SIDE-f.y));
		else change(f.x+dx,f.y+dy,f.w,f.h);
		e.preventDefault();
	});
	$("f-light").oninput = draw;
	$("f-face").onclick = () => setPhoto(drawFace(newSeed()));
	$("f-other").onclick = () => setPhoto(drawOther(newSeed()));
	$("f-try-eyes").onclick = () => { f = {...EYES}; draw(); };
	photoChanged.push(draw);
}

/* ---------- 3. The table of the sums ---------- */

function sumsLesson(){
	const N = 8;
	let image, r = {x:2,y:3,w:4,h:3}, from;

	function cells(id){
		$(id).replaceChildren(...Array.from({length:N*N},() => document.createElement("div")));
		return [...$(id).children];
	}
	const pixels = cells("s-pixels"), table = cells("s-table");

	function draw(){
		use(image);
		const sums = ask("table"), inside = [];
		pixels.forEach((d,i) => {
			const x = i%N, y = Math.floor(i/N), is = x>=r.x && x<r.x+r.w && y>=r.y && y<r.y+r.h;
			d.textContent = image.pixels[i];
			d.className = is ? "in" : "";
			if(is) inside.push(image.pixels[i]);
		});

		const corners = [["D",r.x+r.w-1,r.y+r.h-1,1],["B",r.x+r.w-1,r.y-1,-1],["C",r.x-1,r.y+r.h-1,-1],["A",r.x-1,r.y-1,1]];
		table.forEach((d,i) => { d.textContent = sums[i]; d.className = ""; });
		const terms = [];
		for(const [name,x,y,sign] of corners){
			const there = x>=0 && y>=0;
			terms.push((sign<0 ? " − " : name==="D" ? "" : " + ")+(there ? sums[y*N+x] : 0));
			if(!there) continue;
			const d = table[y*N+x], i = document.createElement("i");
			i.textContent = (sign<0 ? "−" : "+")+name;
			d.append(i);
			d.className = "corner"+(sign<0 ? " minus" : "");
		}
		const total = m._lesson_sum(r.x,r.y,r.w,r.h);
		$("s-slow").textContent = `${inside.join(" + ")} = ${m._lesson_slow_sum(r.x,r.y,r.w,r.h)}   (${plural(inside.length,"number")})`;
		$("s-fast").textContent = `D − B − C + A = ${terms.join("")} = ${total}   (4 numbers)`;
	}

	drag($("s-pixels"),(e,first) => {
		const box = $("s-pixels").getBoundingClientRect();
		const x = clamp(Math.floor((e.clientX-box.left)/box.width*N),0,N-1), y = clamp(Math.floor((e.clientY-box.top)/box.height*N),0,N-1);
		if(first) from = {x,y};
		r = {x:Math.min(x,from.x),y:Math.min(y,from.y),w:Math.abs(x-from.x)+1,h:Math.abs(y-from.y)+1};
		draw();
	});
	const other = () => { image = {width:N,height:N,pixels:Uint8Array.from({length:N*N},() => Math.floor(Math.random()*10))}; draw(); };
	$("s-new").onclick = other;
	other();

	$("s-race").onclick = () => {
		use(pixelsOf("draw_picture",[1,400,300,3],400,300));
		//More and more times, until there is something to measure
		function time(slow){
			for(let times=100;;times*=4){
				const start = performance.now();
				m._lesson_repeat(slow,0,50,200,200,times);
				const ms = performance.now()-start;
				if(ms>60) return 1000*ms/times;
			}
		}
		const slow = time(1), fast = time(0);
		const show = v => v>=1 ? v.toFixed(1) : v.toPrecision(1);
		$("s-result").textContent = `In this computer: one by one, ${show(slow)} millionths of a second for each rectangle. With the table, ${show(fast)}. `+
			`That is ${many(Number((slow/fast).toPrecision(2)))} times faster.`;
	};
}

/* ---------- 4 to 6. The 80 examples ---------- */

const HALF = 40;
let examples;
const isFace = i => i<HALF;

const SVG = "http://www.w3.org/2000/svg";
function svg(name,attributes,text){
	const e = document.createElementNS(SVG,name);
	for(const k in attributes) e.setAttribute(k,attributes[k]);
	if(text!==undefined) e.textContent = text;
	return e;
}

function ruleLesson(){
	const plot = $("r-plot"), H = 400, T = 27, MIDDLE = 200;
	let W;		//Narrower on a phone, or everything would be tiny
	const CHOICES = [["Eyes and cheeks",EYES],["Nose and its sides",{type:2,x:6,y:8,w:12,h:8}],["Left and right",{type:0,x:2,y:4,w:20,h:16}]];
	const urls = examples.map(e => greyCanvas(e).toDataURL());
	let f = CHOICES[0][1], values, line = 0, direction = 1, scale, found = null;

	function choose(feature,note=""){
		f = feature;
		values = ask("values",...asArgs(f));
		const min = Math.min(...values), max = Math.max(...values), margin = (max-min)*0.06;
		scale = {min:min-margin,max:max+margin};
		Object.assign($("r-line"),{min:scale.min,max:scale.max});
		line = scale.min+(max-min)*0.25;
		direction = 1;
		$("r-note").textContent = note;
		draw();
	}
	const X = v => 20+(W-40)*(v-scale.min)/(scale.max-scale.min);

	function draw(){
		W = plot.clientWidth<600 ? 430 : 900;
		plot.setAttribute("viewBox",`0 0 ${W} ${H}`);
		$("r-line").value = line;
		const says = ask("rule",...asArgs(f),line,direction);
		const parts = [], at = X(line), below = direction===1;
		parts.push(svg("rect",{x:below ? 0 : at,y:0,width:below ? at : W-at,height:H-24,fill:css("--wash")}));
		parts.push(svg("line",{x1:0,x2:W,y1:MIDDLE,y2:MIDDLE,stroke:css("--line")}));

		//Pictures with about the same value go one on top of the other
		for(const faces of [true,false]){
			const columns = {}, mine = [];
			for(const [v,i] of values.map((v,i) => [v,i]).filter(([v,i]) => isFace(i)===faces).sort((a,b) => a[0]-b[0])){
				const column = Math.floor(X(v)/T);
				mine.push([v,i,column,columns[column] = (columns[column] ?? -1)+1]);
			}
			const step = Math.min(T+1,(MIDDLE-T-30)/Math.max(1,...Object.values(columns)));
			for(const [v,i,column,level] of mine){
				const x = clamp(X(v)-T/2,0,W-T), y = faces ? MIDDLE-4-T-level*step : MIDDLE+4+level*step;
				const wrong = (says[i]===1)!==faces, g = svg("g",{});
				g.append(svg("image",{href:urls[i],x,y,width:T,height:T}));
				if(wrong){
					g.append(svg("rect",{x:x+1,y:y+1,width:T-2,height:T-2,fill:"none",stroke:"#d63a3b","stroke-width":3}));
				}
				g.append(svg("title",{},`${faces ? "A face" : "Not a face"}, value ${signed(v,2)}. The rule says: ${says[i]===1 ? "face" : "not a face"}${wrong ? " (wrong)" : ""}`));
				parts.push(g);
			}
		}
		parts.push(svg("text",{x:8,y:18,class:"strong"},"40 faces"),svg("text",{x:8,y:H-34,class:"strong"},"40 other things"));
		parts.push(svg("line",{x1:at,x2:at,y1:0,y2:H-24,stroke:css("--text"),"stroke-width":3}));
		parts.push(svg("circle",{cx:at,cy:MIDDLE,r:9,fill:css("--text"),stroke:css("--surface"),"stroke-width":2}));
				parts.push(svg("text",{x:clamp(at,60,W-60),y:H-6,"text-anchor":"middle",class:"strong"},"line: "+signed(line,2)));
		if(at>170) parts.push(svg("text",{x:at-65,y:H-6,"text-anchor":"end"},below ? "◀ says “face”" : "◀ says “not a face”"));
		if(at<W-200) parts.push(svg("text",{x:at+65,y:H-6},below ? "says “not a face” ▶" : "says “face” ▶"));
		plot.replaceChildren(...parts);

		const missed = says.filter((s,i) => isFace(i) && s!==1).length, invented = says.filter((s,i) => !isFace(i) && s===1).length;
		$("r-score").textContent = `${plural(missed+invented,"mistake")} in 80: ${plural(missed,"face")} missed, and ${invented} other thing${invented===1 ? "" : "s"} taken for a face`;
		[...$("r-features").children].forEach(b => b.setAttribute("aria-pressed",b.feature===f));
	}

	function chip(name,feature){
		const b = document.createElement("button");
		b.feature = feature;
		b.append(tile(examples[0],feature,48),name);
		b.onclick = () => choose(feature);
		$("r-features").append(b);
	}
	CHOICES.forEach(c => chip(...c));

	drag(plot,e => {
		const box = plot.getBoundingClientRect();
		line = clamp(scale.min+((e.clientX-box.left)/box.width*W-20)/(W-40)*(scale.max-scale.min),scale.min,scale.max);
		draw();
	});
	addEventListener("resize",draw);
	$("r-line").oninput = () => { line = +$("r-line").value; draw(); };
	$("r-flip").onclick = () => { direction = -direction; draw(); };
	function best(){
		[line,direction] = ask("best_cut",...asArgs(f));
		draw();
	}
	$("r-best").onclick = () => { best(); $("r-note").textContent = "This is the best line for this pattern. No other makes fewer mistakes."; };
	$("r-all").onclick = () => {
		const answer = ask("best_feature");
		if(!found) chip("The best of all",found = feature(answer));
		choose(found);
		best();
		$("r-note").textContent = `It tried ${many(answer[5])} patterns, each with every possible line. This is the one with fewest mistakes.`;
	};
	choose(f);
}

function learningLesson(){
	const MAX_ROUNDS = 12;
	let team, mistakes, chosen;
	const tiles = examples.map((image,i) => {
		const b = document.createElement("button");
		b.append(tile(image,null,96));
		b.onclick = () => { chosen = chosen===i ? null : i; draw(); };
		return b;
	});
	$("l-faces").append(...tiles.slice(0,HALF));
	$("l-others").append(...tiles.slice(HALF));

	function draw(){
		const weights = ask("weights"), votes = team.length ? ask("votes") : examples.map(() => null);
		tiles.forEach((b,i) => {
			//The area is the importance
			b.style.setProperty("--size",clamp(38*Math.sqrt(weights[i]*examples.length),14,130).toFixed(1)+"px");
			const wrong = votes[i]!==null && (votes[i]>=0.5)!==isFace(i);
			b.className = "tile"+(wrong ? " wrong" : "")+(i===chosen ? " chosen" : "");
			b.setAttribute("aria-label",`${isFace(i) ? "Face" : "Not a face"} ${i%HALF+1}${wrong ? ", the team is wrong" : ""}`);
		});

		const now = mistakes[mistakes.length-1];
		$("l-score").textContent = !team.length ? "No rules yet. All the pictures have the same importance." :
			`${plural(team.length,"rule")}: ${now ? "the team is wrong on "+now+" of the 80 pictures" : "the team is right on all the 80 pictures!"}`;
		$("l-next").disabled = team.length>=MAX_ROUNDS;

		$("l-votes").textContent = "";
		if(chosen!=null) $("l-votes").textContent = team.length ?
			`On this one, the rules that say “face” have ${percent(votes[chosen])} of the total strength. The team needs at least half to say “face”, so it says “${votes[chosen]>=0.5 ? "face" : "not a face"}”. ${(votes[chosen]>=0.5)===isFace(chosen) ? "It is right." : "It is wrong."}` :
			"There are no rules to vote yet.";

		const most = Math.max(...team.map(r => r.votes));
		$("l-team").replaceChildren(...team.map((r,i) => {
			const div = document.createElement("div"), right = document.createElement("span"), bar = document.createElement("div");
			bar.className = "bar";
			bar.style.width = 100*r.votes/most+"%";
			right.append(`strength ${r.votes.toFixed(1)}`,bar);
			div.append(String(i+1),tile(examples[0],r.f,48),right);
			return div;
		}));
		if(!team.length) $("l-team").textContent = "Empty. Press “Add a rule”.";
		chart();
	}

	function chart(){
		const W = 460, H = 250, L = 34, B = 48, top = Math.max(15,...mistakes), x = i => L+(W-L-14)*i/(MAX_ROUNDS-1), y = v => 12+(H-B-12)*(1-v/top);
		$("l-chart").setAttribute("viewBox",`0 0 ${W} ${H}`);
		const parts = [];
		for(let v=0;v<=top;v+=5) parts.push(svg("line",{x1:L,x2:W,y1:y(v),y2:y(v),stroke:css("--grid")}),svg("text",{x:L-8,y:y(v)+5,"text-anchor":"end"},v));
		for(let i=0;i<MAX_ROUNDS;i++) parts.push(svg("text",{x:x(i),y:H-26,"text-anchor":"middle"},i+1));
		parts.push(svg("text",{x:(W+L)/2,y:H-5,"text-anchor":"middle"},"rules in the team"));
		if(mistakes.length>1) parts.push(svg("polyline",{points:mistakes.map((v,i) => x(i)+","+y(v)).join(" "),fill:"none",stroke:css("--series"),"stroke-width":2,"stroke-linejoin":"round"}));
		mistakes.forEach((v,i) => {
			const g = svg("g",{});
			g.append(svg("circle",{cx:x(i),cy:y(v),r:14,fill:"transparent"}),svg("circle",{cx:x(i),cy:y(v),r:5,fill:css("--series"),stroke:css("--surface"),"stroke-width":2}),
				svg("title",{},`With ${plural(i+1,"rule")}, ${plural(v,"mistake")}`));
			parts.push(g);
		});
		if(mistakes.length){
			const i = mistakes.length-1;
			parts.push(svg("text",{x:x(i),y:y(mistakes[i])-12,"text-anchor":"middle",class:"strong"},mistakes[i]));
		}
		$("l-chart").replaceChildren(...parts);
	}

	$("l-next").onclick = () => {
		const r = ask("round");
		if(!r.length) return;
		team.push({f:feature(r),votes:r[7]});
		mistakes.push(ask("votes").filter((v,i) => (v>=0.5)!==isFace(i)).length);
		draw();
	};
	const start = () => { m._lesson_rounds(); team = []; mistakes = []; chosen = null; draw(); };
	$("l-again").onclick = start;
	start();
}

/* ---------- 5. Every pattern ---------- */

function everyLesson(){
	const canvas = $("e-canvas"), CELL = canvas.width/SIDE;
	const list = rows(ask("list"),5).map(feature), still = matchMedia("(prefers-reduced-motion:reduce)");

	//The patterns of each size come together in the list, one for each place
	const sizes = [], sizeOf = [];
	list.forEach((f,i) => {
		const last = sizes[sizes.length-1];
		if(!last || last.type!==f.type || last.w!==f.w || last.h!==f.h) sizes.push({type:f.type,w:f.w,h:f.h,first:i,places:0});
		sizes[sizes.length-1].places++;
		sizeOf.push(sizes[sizes.length-1]);
	});

	//Calculated when they are needed
	const mistakes = [], bests = [];
	const wrong = i => mistakes[i] ??= Math.round(ask("best_cut",...asArgs(list[i]))[2]*examples.length);
	function bestUntil(i){
		for(let k=bests.length;k<=i;k++) bests.push(k && wrong(bests[k-1])<=wrong(k) ? bests[k-1] : k);
		return bests[i];
	}

	let at = 0, timer = null, mapOf = null;

	function draw(picture=true){
		const f = list[at], size = sizeOf[at], best = bestUntil(at);
		$("e-score").textContent = `Pattern ${many(at+1)} of ${many(list.length)}`;
		$("e-at").value = at;
		$("e-best").replaceChildren(tile(examples[0],list[best],96));
		$("e-best-text").textContent = `The best until here: pattern ${many(best+1)}, with ${plural(wrong(best),"mistake")}`;
		if(!picture) return;

		const c = show(canvas,examples[0]);
		drawPattern(c,f,CELL,0,0,0.6);
		c.lineWidth = 3;
		c.strokeStyle = css("--handle");
		c.strokeRect(f.x*CELL,f.y*CELL,f.w*CELL,f.h*CELL);

		const same = sizes.filter(s => s.type===f.type);
		$("e-size").max = same.length-1;
		$("e-size").value = same.indexOf(size);
		$("e-size-value").textContent = `${f.w} × ${f.h} pixels, ${plural(size.places,"place")}`;
		[...$("e-types").children].forEach((b,i) => b.setAttribute("aria-pressed",i===f.type));

		//While it goes through the list, only the places that were already tried
		const map = $("e-map"), columns = list.slice(size.first,size.first+size.places).filter(p => p.y===0).length;
		if(mapOf!==size){
			mapOf = size;
			map.style.gridTemplateColumns = `repeat(${columns},1fr)`;
			map.replaceChildren(...Array.from({length:size.places},() => document.createElement("button")));
			[...map.children].forEach((b,k) => { b.tabIndex = -1; b.style.gridArea = `${list[size.first+k].y/4+1} / ${list[size.first+k].x/4+1}`; b.onclick = () => go(size.first+k); });
		}
		[...map.children].forEach((b,k) => {
			const i = size.first+k, tried = !timer || i<=at;
			b.textContent = tried ? wrong(i) : "";
			b.style.setProperty("--strength",tried ? Math.round(70*clamp((40-wrong(i))/38,0,1))+"%" : "0%");
			b.classList.toggle("now",i===at);
			b.setAttribute("aria-label",tried ? `Column ${list[i].x+1}, row ${list[i].y+1}: ${plural(wrong(i),"mistake")}` : "Not tried yet");
		});
	}

	function stop(){
		clearTimeout(timer);
		timer = null;
		$("e-play").textContent = "Go one by one";
		$("e-all").textContent = "Try the whole list";
	}
	function go(i){
		stop();
		$("e-note").textContent = "";
		at = clamp(i,0,list.length-1);
		draw();
	}
	//The most similar pattern, among those of a size
	const near = (size,x,y) => {
		let best = size.first;
		const far = i => Math.hypot(list[i].x-x,list[i].y-y);
		for(let i=size.first;i<size.first+size.places;i++) if(far(i)<far(best)) best = i;
		return best;
	};

	$("e-play").onclick = () => {
		if(timer) return go(at);
		if(at===list.length-1) at = -1;
		$("e-note").textContent = "First every place, then a taller one, later a wider one, and in the end the next shape.";
		$("e-play").textContent = "Stop";
		const next = () => {
			timer = setTimeout(next,450);
			at++;
			if(at===list.length-1) stop();
			draw();
		};
		next();
	};
	$("e-all").onclick = () => {
		if(timer) return go(at);
		const start = performance.now(), TIME = still.matches ? 1 : 9000;
		let shown = 0;
		$("e-note").textContent = "";
		$("e-all").textContent = "Stop";
		const next = () => {
			const now = performance.now(), part = Math.min(1,(now-start)/TIME);
			at = Math.floor((list.length-1)*part);
			if(part<1){
				timer = setTimeout(next,40);
				draw(now-shown>400);		//All of them would only be a flicker
				if(now-shown>400) shown = now;
				return;
			}
			const best = bestUntil(at);
			go(best);
			$("e-note").textContent = `It tried all the ${many(list.length)} patterns. The winner is number ${many(best+1)}, with ${plural(wrong(best),"mistake")} in 80 pictures. This is how a rule is chosen.`;
		};
		next();
	};
	$("e-at").max = list.length-1;
	$("e-at").oninput = () => go(+$("e-at").value);
	$("e-size").oninput = () => {
		const f = list[at];
		go(near(sizes.filter(s => s.type===f.type)[+$("e-size").value],f.x,f.y));
	};
	for(let type=0;type<5;type++){
		const b = document.createElement("button"), n = list.filter(f => f.type===type).length;
		b.append(patternIcon({type,x:3,y:3,w:18,h:18}),many(n));
		b.setAttribute("aria-label",`${SHAPES[type]}, ${many(n)} patterns`);
		b.title = SHAPES[type];
		b.onclick = () => {
			const f = list[at], mine = sizes.filter(s => s.type===type), far = s => Math.hypot(s.w-f.w,s.h-f.h);
			go(near(mine.reduce((a,s) => far(s)<far(a) ? s : a),f.x,f.y));
		};
		$("e-types").append(b);
	}
	drag(canvas,e => {
		const p = pointer(canvas,e), s = sizeOf[at];
		go(near(s,p.x/CELL-s.w/2,p.y/CELL-s.h/2));
	});
	canvas.addEventListener("keydown",e => {
		if(!ARROWS[e.key]) return;
		go(near(sizeOf[at],list[at].x+4*ARROWS[e.key][0],list[at].y+4*ARROWS[e.key][1]));
		e.preventDefault();
	});
	draw();

	windowLesson(list[bestUntil(list.length-1)],() => list[at],still);
}

//The second part: f is the pattern of a rule that was already chosen
function windowLesson(f,chosen,still){
	const canvas = $("w-canvas"), W = 320, H = 240, Z = canvas.width/W;
	const picture = pixelsOf("draw_picture",[4,W,H,3],W,H), base = greyCanvas(picture);
	const w = {x:0,y:0,side:0};
	let timer = null, line, direction;

	//The windows that the program looks at, of each size
	use(picture);
	const count = new Map();
	for(const [,,side] of rows(ask("scan",0,36),4)) count.set(side,(count.get(side) || 0)+1);
	const sides = [...count.keys()].sort((a,b) => a-b), total = [...count.values()].reduce((a,b) => a+b,0);

	function draw(){
		const c = canvas.getContext("2d");
		c.imageSmoothingEnabled = false;
		c.drawImage(base,0,0,canvas.width,canvas.height);
		drawPattern(c,f,w.side/SIDE*Z,w.x*Z,w.y*Z,0.6);
		for(const [width,color] of [[6,"rgba(0,0,0,.65)"],[4,css("--handle")]]){
			c.lineWidth = width;
			c.strokeStyle = color;
			c.strokeRect(w.x*Z,w.y*Z,w.side*Z,w.side*Z);
		}
		drawPattern(show($("w-inside"),greyFrom(base,SIDE,SIDE,w.x,w.y,w.side,w.side)),f,$("w-inside").width/SIDE,0,0,0.5);

		use(picture);
		const value = ask("feature",...asArgs(f),w.x,w.y,w.side)[3], yes = direction===1 ? value<line : value>line;
		$("w-says").textContent = `This rule says: ${yes ? "face" : "not a face"}`;
		$("w-size").value = sides.indexOf(w.side);
		$("w-size-value").textContent = `${w.side} × ${w.side} pixels`;
		$("w-count").textContent = `In this picture, the program looks at ${many(count.get(w.side))} windows of this size, and at ${many(total)} in all, of ${sides.length} sizes. One rule alone says “face” too often: that is why there will be a team.`;
	}
	function move(x,y,side=w.side){
		w.side = side;
		w.x = clamp(Math.round(x),0,W-side);
		w.y = clamp(Math.round(y),0,H-side);
		draw();
	}
	function rule(pattern){
		f = pattern;
		[line,direction] = ask("best_cut",...asArgs(f));
	}
	function stop(){
		clearTimeout(timer);
		timer = null;
		$("w-play").textContent = "Move the window";
	}

	$("w-play").onclick = () => {
		if(timer) return stop();
		//Only some of the windows, or it would take hours
		const path = [];
		sides.filter((s,i) => i%2===0).forEach(side => {
			const across = Math.max(1,Math.ceil((W-side)/Math.max(side/2,34))), down = Math.max(1,Math.ceil((H-side)/Math.max(side/2,40)));
			for(let j=0;j<=down;j++) for(let i=0;i<=across;i++) path.push([(W-side)*i/across,(H-side)*j/down,side]);
		});
		$("w-play").textContent = "Stop";
		const next = () => {
			if(!path.length) return stop();
			timer = setTimeout(next,still.matches ? 700 : 170);
			move(...path.shift());
		};
		next();
	};
	$("w-pattern").onclick = () => { rule(chosen()); draw(); };
	$("w-size").max = sides.length-1;
	$("w-size").oninput = () => {
		stop();
		const side = sides[+$("w-size").value];
		move(w.x+(w.side-side)/2,w.y+(w.side-side)/2,side);
	};
	let from;
	drag(canvas,(e,first) => {
		const p = pointer(canvas,e), x = p.x/Z, y = p.y/Z;
		stop();
		if(first){
			const inside = x>=w.x && x<w.x+w.side && y>=w.y && y<w.y+w.side;
			from = inside ? {x:x-w.x,y:y-w.y} : {x:w.side/2,y:w.side/2};
		}
		move(x-from.x,y-from.y);
	});
	canvas.addEventListener("keydown",e => {
		if(!ARROWS[e.key]) return;
		stop();
		move(w.x+4*ARROWS[e.key][0],w.y+4*ARROWS[e.key][1]);
		e.preventDefault();
	});
	rule(f);
	move(157,66,sides[3]);
}

/* ---------- 7. The cascade ---------- */

function cascadeLesson(){
	const canvas = $("c-canvas"), W = 320, H = 240, Z = canvas.width/W;
	let picture, base, stages, w = {x:0,y:0,side:56}, boxes = [], seed = 4, scanning = 0;

	function load(){
		stages = [];
		for(let s=0;;s++){
			const list = rows(ask("stage",0,s),6);
			if(!list.length) break;
			stages.push(list.map(feature));
		}
	}
	function newPicture(){
		picture = pixelsOf("draw_picture",[seed,W,H,3],W,H);
		base = greyCanvas(picture);
		reset();
	}
	function reset(){
		scanning++;
		boxes = [];
		$("c-result").hidden = true;
		$("c-scan").disabled = false;
		move(w.x,w.y,w.side);
	}
	function move(x,y,side){
		w.side = clamp(Math.round(side),SIDE,100);
		w.x = clamp(Math.round(x),0,W-w.side);
		w.y = clamp(Math.round(y),0,H-w.side);
		draw();
	}
	function paint(){
		const c = canvas.getContext("2d");
		c.imageSmoothingEnabled = false;
		c.drawImage(base,0,0,canvas.width,canvas.height);
		return c;
	}
	function square(c,x,y,side,color,width){
		c.lineWidth = width+2;
		c.strokeStyle = "rgba(0,0,0,.65)";
		c.strokeRect(x*Z,y*Z,side*Z,side*Z);
		c.lineWidth = width;
		c.strokeStyle = color;
		c.strokeRect(x*Z,y*Z,side*Z,side*Z);
	}

	function draw(){
		use(picture);
		const looked = rows(ask("window",0,w.x,w.y,w.side),2), last = looked[looked.length-1], yes = looked.length===stages.length && last[0]>=last[1];
		const c = paint();
		boxes.forEach(([x,y,side]) => square(c,x,y,side,"#45e070",3));
		square(c,w.x,w.y,w.side,css("--handle"),3);
		drawPattern(c,stages[looked.length-1][0],w.side/SIDE*Z,w.x*Z,w.y*Z,0.4);

		$("c-verdict").textContent = yes ? "All the teams say yes: it is a face!" : `Team ${looked.length} says no. The window is thrown away.`;
		const inside = greyFrom(base,SIDE,SIDE,w.x,w.y,w.side,w.side);
		$("c-stages").replaceChildren(...stages.map((team,i) => {
			const li = document.createElement("li"), middle = document.createElement("div"), end = document.createElement("span");
			const icon = tile(inside,null,48), ic = icon.getContext("2d");
			team.slice(0,3).forEach(f => drawPattern(ic,f,2,0,0,0.45));
			middle.append(`Team ${i+1}: ${plural(team.length,"rule")}`);
			if(i<looked.length){
				const [votes,needed] = looked[i], ok = votes>=needed, bar = document.createElement("div");
				bar.className = "votes";
				bar.title = `${percent(votes)} of the votes. It asks for ${percent(needed)}`;
				bar.innerHTML = `<span style="width:${100*votes}%"></span><i style="left:${100*Math.min(needed,0.995)}%"></i>`;
				middle.append(bar);
				end.className = ok ? "yes" : "no";
				end.textContent = ok ? "✓" : "✗";
				end.setAttribute("aria-label",ok ? "yes" : "no");
			}else{
				li.className = "off";
				middle.append(" (not asked)");
			}
			li.append(icon,middle,end);
			return li;
		}));
	}

	$("c-scan").onclick = () => {
		use(picture);
		const windows = rows(ask("scan",0,36),4), found = rows(ask("find",0,36,0),4).filter(b => b[3]>=3);
		const mine = ++scanning, start = performance.now(), TIME = matchMedia("(prefers-reduced-motion:reduce)").matches ? 0 : 2500;
		$("c-scan").disabled = true;

		//Each window leaves a mark in its centre, stronger if it went further. Then, the faces
		const c = paint();
		c.fillStyle = "rgba(0,0,0,.55)";
		c.fillRect(0,0,canvas.width,canvas.height);
		let next = 0;
		function step(){
			if(mine!==scanning) return;
			const until = TIME ? Math.min(windows.length,Math.ceil(windows.length*(performance.now()-start)/TIME)) : windows.length;
			for(;next<until;next++){
				const [x,y,side,passed] = windows[next];
				if(!passed) continue;
				c.fillStyle = `rgba(255,196,0,${0.05+0.6*(passed/stages.length)**2})`;
				c.beginPath();
				c.arc((x+side/2)*Z,(y+side/2)*Z,3,0,7);
				c.fill();
			}
			if(next<windows.length) return requestAnimationFrame(step);
			boxes = found;
			found.forEach(([x,y,side]) => square(c,x,y,side,"#45e070",3));
			$("c-scan").disabled = false;
			report(windows,found);
		}
		step();
	};

	function report(windows,found){
		const total = windows.length, left = stages.map((_,i) => windows.filter(v => v[3]>i).length);
		const rules = stages.map(s => s.length), all = rules.reduce((a,b) => a+b,0);
		let used = total*rules[0];
		for(let i=1;i<stages.length;i++) used += left[i-1]*rules[i];
		$("c-title").textContent = `It looked at ${many(total)} windows, and found ${plural(found.length,"face")}`;
		$("c-bars").replaceChildren(...[total,...left].map((n,i) => {
			const line = document.createElement("div");
			line.className = "line";
			line.innerHTML = `<span>${i ? "After team "+i : "At the start"}</span><span class="track"><span class="bar" style="width:${78*n/total}%"></span>${many(n)}</span>`;
			return line;
		}));
		$("c-note").textContent = `All the teams together have ${all} rules, but each window needed only ${(used/total).toFixed(1)}, on average. The yellow dots are the windows that passed at least one team, `+
			"and are stronger the further they went. Around each face there are many.";
		$("c-result").hidden = false;

		use(picture);
		groups = [];
		lookedAt = total;
		for(const [x,y,side,g] of rows(ask("groups",0,36),4)) (groups[g] = groups[g] || []).push([x,y,side]);
		const kept = new Set(rows(ask("find",0,36,0),4).map(b => b.slice(0,3).join()));
		groups.forEach(g => { g.few = g.length<3; g.nested = !kept.has(g[0].join()); });
		join(0);
	}

	//How the windows that say yes are joined, in three steps
	const COLORS = ["#338ced","#e76624","#00a888","#d28e05","#e24d8b","#0aac23","#9887ef","#eb6263"];
	let groups = [], lookedAt = 0;
	function join(step){
		const canvas = $("g-canvas"), c = canvas.getContext("2d"), total = groups.reduce((n,g) => n+g.length,0);
		[...$("g-steps").children].forEach((b,i) => b.setAttribute("aria-pressed",i===step));
		c.imageSmoothingEnabled = false;
		c.drawImage(base,0,0,canvas.width,canvas.height);
		const thin = ([x,y,side],color) => { c.lineWidth = 1.5; c.strokeStyle = color; c.strokeRect(x*Z,y*Z,side*Z,side*Z); };
		const label = ([x,y,side],text) => {
			c.font = "600 20px system-ui,sans-serif";
			const width = c.measureText(text).width+12, left = clamp(x*Z,0,canvas.width-width), top = y*Z>=28 ? y*Z-28 : (y+side)*Z+2;
			c.fillStyle = "rgba(0,0,0,.75)";
			c.fillRect(left,top,width,26);
			c.fillStyle = "#fff";
			c.fillText(text,left+6,top+20);
		};
		const large = groups.filter(g => !g.few), faces = large.filter(g => !g.nested), few = groups.length-large.length, inside = large.length-faces.length;
		if(step===0) groups.flat().forEach(w => thin(w,"rgba(255,196,0,.8)"));
		if(step===1){
			const color = g => g.few ? "#e8eaee" : COLORS[large.indexOf(g)%COLORS.length];
			groups.forEach(g => g.forEach(w => thin(w,color(g))));
			groups.forEach(g => square(c,...g[0],color(g),5));
			groups.forEach(g => label(g[0],String(g.length)));
		}
		if(step===2) faces.forEach(g => { square(c,...g[0],"#45e070",5); label(g[0],plural(g.length,"window")); });

		$("g-text").textContent = !total ? "No window said “yes” in this picture. Try another picture." : [
			`${plural(total,"window")} said “yes”, out of the ${many(lookedAt)} that were looked at.`,
			`They make ${plural(groups.length,"group")}. The number is how many windows each one has. The thick square is the one that passed most easily.`+(few ? " The white ones have fewer than 3 windows." : ""),
			`${plural(faces.length,"group")} ${faces.length===1 ? "stays" : "stay"}.`+(few ? ` ${few} had fewer than 3 windows, and ${few===1 ? "was" : "were"} ignored.` : "")+
				(inside ? ` ${inside} ${inside===1 ? "was" : "were"} inside of another one that had more support, like a nose in a face.` : "")][step];
	}
	[...$("g-steps").children].forEach((b,i) => b.onclick = () => join(i));

	drag(canvas,e => { if(scanning && $("c-scan").disabled) return; const p = pointer(canvas,e); move(p.x/Z-w.side/2,p.y/Z-w.side/2,w.side); });
	canvas.addEventListener("keydown",e => {
		if(!ARROWS[e.key] || $("c-scan").disabled) return;
		move(w.x+4*ARROWS[e.key][0],w.y+4*ARROWS[e.key][1],w.side);
		e.preventDefault();
	});
	$("c-size").oninput = () => { if($("c-scan").disabled) return; const side = +$("c-size").value; move(w.x+(w.side-side)/2,w.y+(w.side-side)/2,side); };
	$("c-help").onclick = () => {
		if($("c-scan").disabled) return;
		use(picture);
		const passing = rows(ask("find",0,36,1),4);
		if(!passing.length) return $("c-verdict").textContent = "No window passes all the teams in this picture.";
		const [x,y,side] = passing[Math.floor(Math.random()*passing.length)];
		$("c-size").value = side;
		move(x,y,side);
	};
	$("c-picture").onclick = () => { seed = newSeed(); newPicture(); };

	//In another thread, for the page to go on working. It gets the same code
	$("c-train").onclick = () => {
		const training = newSeed(), start = performance.now();
		const code = `const createLesson=(()=>{var _scriptName="";return ${createLesson.toString()}})();
			createLesson().then(m => { const n = m._lesson_train_cascade(${training})/4; m._lesson_save(0,m.stringToNewUTF8("/new")); postMessage([n,m.FS.readFile("/new")]); });`;
		const url = URL.createObjectURL(new Blob([code],{type:"text/javascript"})), worker = new Worker(url);
		const clock = setInterval(() => $("c-training").textContent = `Drawing and learning… ${Math.round((performance.now()-start)/1000)} s`,250);
		const end = text => { clearInterval(clock); worker.terminate(); URL.revokeObjectURL(url); $("c-train").disabled = false; $("c-training").textContent = text; };
		$("c-train").disabled = true;
		worker.onerror = () => end("The training did not work in this browser.");
		worker.onmessage = ({data:[n,file]}) => {
			m.FS.writeFile("/new",file);
			if(n<1 || m._lesson_load(0,m.stringToNewUTF8("/new"))<1) return end("This one learnt nothing useful. Try again.");
			load();
			reset();
			end(`Done in ${Math.round((performance.now()-start)/1000)} s: ${plural(n,"team")}, with ${stages.map(s => s.length).join(", ")} rules. The picture above is using it now. Look everywhere again!`);
		};
	};

	if(m._lesson_load(0,m.stringToNewUTF8("/drawings"))<1) throw new Error("The cascade of drawings is missing");
	load();
	newPicture();
	move(120,80,56);
}

/* ---------- 8. Real photos ---------- */

function detectorLesson(){
	const canvas = $("d-canvas"), video = document.createElement("video");
	let photo = null, stream = null;
	video.muted = true;
	video.playsInline = true;
	if(m._lesson_load(1,m.stringToNewUTF8("/faces"))<1) throw new Error("The cascade of the library is missing");

	function draw(){
		$("d-size-value").textContent = $("d-size").value+" pixels";
		if(!photo) return;
		canvas.width = photo.width;
		canvas.height = photo.height;
		const c = canvas.getContext("2d");
		c.drawImage(photo.canvas,0,0);

		const start = performance.now(), size = +$("d-size").value;
		use(photo);
		const found = rows(ask("find",1,size,0),4).filter(b => b[3]>=3), ms = performance.now()-start;
		const line = Math.max(2,photo.width/250);
		if($("d-all").checked){
			c.lineWidth = 1;
			c.strokeStyle = "rgba(255,196,0,.6)";
			rows(ask("find",1,size,1),4).forEach(([x,y,side]) => c.strokeRect(x,y,side,side));
		}
		for(const [width,color] of [[line+3,"rgba(0,0,0,.6)"],[line,"#45e070"]]){
			c.lineWidth = width;
			c.strokeStyle = color;
			found.forEach(([x,y,side]) => c.strokeRect(x,y,side,side));
		}
		$("d-score").textContent = `${found.length ? plural(found.length,"face") : "No faces"} found, in ${Number((ms/1000).toPrecision(ms<1000 ? 1 : 2))} s`;
	}

	function stop(){
		if(stream) stream.getTracks().forEach(t => t.stop());
		stream = null;
		$("d-camera").textContent = "Use the camera";
	}
	function frame(){
		if(!stream) return;
		if(video.videoWidth){
			const scale = Math.min(1,480/video.videoWidth);
			photo = greyFrom(video,Math.round(video.videoWidth*scale),Math.round(video.videoHeight*scale));
			draw();
		}
		setTimeout(() => requestAnimationFrame(frame),30);
	}

	$("d-file").onchange = async e => {
		if(!e.target.files.length) return;
		stop();
		try{
			photo = await readPhoto(e.target.files[0],900);
			draw();
		}catch(error){
			$("d-score").textContent = "This file could not be opened as a photo.";
		}
		e.target.value = "";
	};
	$("d-camera").onclick = async () => {
		if(stream) return stop();
		try{
			stream = await navigator.mediaDevices.getUserMedia({video:{width:640,facingMode:"user"}});
			video.srcObject = stream;
			await video.play();
			$("d-camera").textContent = "Stop the camera";
			frame();
		}catch(error){
			stop();
			$("d-score").textContent = "The camera could not be used. The browser may be asking for permission, or have it blocked for this page.";
		}
	};
	$("d-size").oninput = $("d-all").onchange = () => { if(!stream) draw(); else $("d-size-value").textContent = $("d-size").value+" pixels"; };

	//To begin with, a drawing
	const drawn = pixelsOf("draw_picture",[4,640,480,3],640,480);
	photo = {...drawn,canvas:greyCanvas(drawn)};
	draw();
}

/* ---------- The page ---------- */

function frame(){
	//Opened with a double click, there is no site around the page
	if(location.protocol==="file:") document.querySelectorAll('a[href="../"]').forEach(a => a.href = "https://github.com/danoan/faces-rec");

	const sections = [...document.querySelectorAll("main section")];
	sections.forEach((s,i) => {
		const li = document.createElement("li"), a = document.createElement("a"), n = document.createElement("b");
		a.href = "#"+s.id;
		n.textContent = i+1;
		a.append(n,s.dataset.title);
		li.append(a);
		$("steps").append(li);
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
		const details = document.createElement("details"), summary = document.createElement("summary");
		summary.textContent = "See the code";
		details.append(summary,...div.childNodes);
		for(const piece of CODE[div.dataset.code]){
			const where = document.createElement("p"), pre = document.createElement("pre"), code = document.createElement("code");
			where.className = "where";
			where.textContent = `${piece.file}, line ${piece.line}`;
			code.textContent = piece.text;
			pre.append(code);
			details.append(where,pre);
		}
		div.replaceWith(details);
	}
}

frame();
createLesson().then(module => {
	m = module;
	pixelsLesson();
	patternsLesson();
	setPhoto(drawFace(105));
	sumsLesson();
	const n = m._lesson_training(HALF,HALF,2);
	examples = Array.from({length:n},(_,i) => pixelsOf("training_image",[i],SIDE));
	ruleLesson();
	learningLesson();
	cascadeLesson();
	everyLesson();		//After the cascade is loaded, because it asks which windows it looks at
	detectorLesson();
	matchMedia("(prefers-color-scheme:dark)").addEventListener("change",() => location.reload());
	document.documentElement.dataset.ready = "yes";
}).catch(error => {
	$("problem").hidden = false;
	$("problem").textContent = "The lesson could not start in this browser: "+error.message;
});
