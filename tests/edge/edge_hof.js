let nums = [1, 2, 3, 4];
let doubled = nums.map(x => x * 2);
console.log(doubled.join(","));

let evens = nums.filter(x => x % 2 === 0);
console.log(evens.join(","));

let total = nums.reduce((a, b) => a + b, 0);
console.log(total);

let found = nums.find(x => x > 2);
console.log(found);
console.log(nums.some(x => x === 4));
console.log(nums.every(x => x > 0));
