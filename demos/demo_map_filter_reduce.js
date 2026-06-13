// Demo: map / filter / reduce (and find, some, every)

let numbers = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10];

let doubled = numbers.map(x => x * 2);
console.log("map (x * 2):     " + doubled.join(", "));

let evens = numbers.filter(x => x % 2 === 0);
console.log("filter (evens):  " + evens.join(", "));

let sum = numbers.reduce((acc, x) => acc + x, 0);
console.log("reduce (sum):    " + sum);

let product = numbers.reduce((acc, x) => acc * x, 1);
console.log("reduce (product):" + product);

let firstBig = numbers.find(x => x > 5);
console.log("find (> 5):      " + firstBig);

console.log("some (> 9):      " + numbers.some(x => x > 9));
console.log("every (> 0):     " + numbers.every(x => x > 0));

let words = ["hello", "world", "js"];
let upper = words.map(w => w.toUpperCase());
console.log("map (upper):     " + upper.join(", "));

let longWords = words.filter(w => w.length > 4);
console.log("filter (len>4):  " + longWords.join(", "));

let lengths = words.reduce((acc, w) => acc + w.length, 0);
console.log("reduce (chars):  " + lengths);
