// Demo: arrays — create, mutate, spread, reverse, join

let fruits = ["apple", "banana", "cherry"];
console.log("Original: " + fruits.join(", "));

fruits.push("date");
console.log("After push: " + fruits.join(", "));

console.log("Popped: " + fruits.pop());
console.log("After pop: " + fruits.join(", "));

let nums = [1, 2, 3, 4, 5];
let copy = [...nums];
let reversed = [...nums].reverse();

console.log("Original nums: " + nums.join(", "));
console.log("Copy (spread):   " + copy.join(", "));
console.log("Reversed:        " + reversed.join(", "));

let removed = nums.splice(1, 2, 99, 100);
console.log("Splice removed:  " + removed.join(", "));
console.log("After splice:    " + nums.join(", "));

console.log("includes(99):  " + nums.includes(99));
console.log("indexOf(100):  " + nums.indexOf(100));

let sorted = [3, 1, 4, 1, 5].sort();
console.log("Sorted:          " + sorted.join(", "));

let merged = [0, ...nums, 200];
console.log("Merged:          " + merged.join(", "));
