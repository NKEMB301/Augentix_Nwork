var typestr = { number: "float", string: "string", boolean: "boolean" };
function trans_one(out, o, a, p) {
	var p_key = a >= 0 ? a : a + "Property";
	if (typeof (p[p_key]) == "object" &&
		typeof (p[p_key][0]) == "undefined") {
		out[p_key] = p[p_key];
	}
	else {
		out[p_key] = {};
	}
	out[p_key].type = typestr[typeof (o[a])];
	if (Number.isInteger(o[a])) {
		out[p_key].type = "int";
	}
	if (out[p_key].type == "boolean") {
		delete out[p_key];
	}
	return out;
}

function trans(o, p) {
	var out = {};
	if (o == null) {
		return out;
	}
	if (typeof (o[0]) != "undefined") {
		out = [];
	}
	if (typeof (p) == "undefined") {
		p = {};
	}

	for (var a in o) {
		switch (typeof (o[a])) {
			case "object":
				let orig = o[a];
				if (orig[0] != null && typeof (orig[0]) != "object") {
					a += "Property";
				}
				out[a] = trans(orig, p[a]);
				if (Object.keys(out[a]).length == 0) {
					delete out[a];
				}
				break;
			default:
				if (a > 0) {
					return out;
				}
				trans_one(out, o, a, p);
		}
	}
	return out;
}

function getObj(obj, path) {
	const paths = path.split(/[.\[\]]+/g);
	let res = obj;
	let tempPath;
	while ((tempPath = paths.shift())) {
		if (res[tempPath] == null) {
			res = res[tempPath + "Property"];
		}
		else {
			res = res[tempPath];
		}
	}
	if (res == null) {
		console.log("error: " + path + " is undefined");
		return [0];
	}
	return res;
}

function start_trans() {
	if (process.argv.length < 5) {
		return console.error("usage: node make_property.js <template> <product> <property>");
	}
	try {
		const fs = require('fs');

		try {
			var template_txt = fs.readFileSync(process.argv[2], 'utf-8');
			var product_txt = fs.readFileSync(process.argv[3], 'utf-8');
			var property_txt = fs.readFileSync(process.argv[4], 'utf-8');
		}
		catch (error) {
			return console.error("read files fail: " + error);
		}

		try {
			var template = JSON.parse(template_txt.replace(/\.0/g, ".13579"));
			var product = JSON.parse(product_txt.replace(/\.0/g, ".13579"));
			var property = JSON.parse(property_txt.replace(/\.0/g, ".13579"));
		}
		catch {
			return console.error("parse json fail!");
		}

		try {
			delete product.Default;
			delete template.Alphabet;
			var obj = {};
			obj.Product = product;
			for (var key in template) {
				obj[key] = template[key];
			}
			obj = trans(obj, property);
		}
		catch (error) {
			return console.error("make property fail: " + error);
		}

		try {
			for (var k in product.Capability.Max) {
				k = k.replace(/\/([^/]*)/g, function (s, s1) {
					return s1 >= 0 ? ("[" + s1 + "]") : ("." + s1);
				});
				getObj(obj, k).splice(1);
			}
		} catch (error) {
			return console.error("array expend " + k + " error: " + error);
		}

		try {
			var str = JSON.stringify(obj, null, "\t");
			str = str.replace(/\.13579/g, ".0");
			str = str.replace(/\r\n/g, "\n");
			str = str.replace(/\{\s*\"type\"[\S\s]*?\n[\s]*\}/g, function (s) {
				s = s.replace(/[\n]+[\s]*/g, " ");
				s = s.replace("{ \"", "{\"").replace(" }", "}");
				return s.replace("[ ", "[").replace(" ]", "]");
			});
			str += "\n";
			fs.writeFileSync(process.argv[4], str);
		}
		catch {
			return console.error("write file fail!");
		}

		console.log("make property success!");
	}
	catch {
		return console.error("make property fail!");
	}
}

start_trans();//usage: node make_property.js <template> <product> <property>
