// Demo: functions (declaration, expression, arrow, closure)

function greet(name) {
  return "Hello, " + name + "!";
}
console.log(greet("World"));

function factorial(n) {
  if (n <= 1) return 1;
  return n * factorial(n - 1);
}
console.log("5! = " + factorial(5));

function isArmstrong(num) {
  let temp = num;
  let sum = 0;
  while (temp > 0) {
    let digit = temp % 10;
    sum += digit ** 3;
    temp = Math.floor(temp / 10);
  }
  return sum === num;
}
console.log("153 is Armstrong: " + isArmstrong(153));

let square = function(x) {
  return x * x;
};
console.log("square(6) = " + square(6));

function makeCounter(start) {
  let count = start;
  return function() {
    count++;
    return count;
  };
}
let counter = makeCounter(100);
console.log(counter());
console.log(counter());

let add = (a, b) => a + b;
console.log("3 + 4 = " + add(3, 4));
