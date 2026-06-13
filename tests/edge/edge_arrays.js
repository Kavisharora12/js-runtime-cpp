let a = [1, 2, 3];
a.push(4);
console.log(a.join(","));
console.log(a.pop());
console.log(a.shift());
let b = a.slice(0);
console.log(b.join(","));
let removed = a.splice(0, 1, 9);
console.log(removed.join(","));
console.log(a.join(","));

let merged = [0, ...a, 10];
console.log(merged.join(","));
