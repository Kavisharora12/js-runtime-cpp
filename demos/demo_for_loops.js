// Demo: for loops
console.log("--- counting 1 to 5 ---");
for (let i = 1; i <= 5; i++) {
  console.log(i);
}

console.log("--- star triangle ---");
for (let i = 1; i <= 5; i++) {
  let row = "";
  for (let j = 1; j <= i; j++) {
    row += "*";
  }
  console.log(row);
}

console.log("--- sum 1..10 ---");
let sum = 0;
for (let k = 1; k <= 10; k++) {
  sum += k;
}
console.log("Sum = " + sum);

console.log("--- while loop ---");
let n = 5;
while (n > 0) {
  console.log(n);
  n--;
}
