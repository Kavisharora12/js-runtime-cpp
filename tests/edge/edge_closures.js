function makeAdder(n) {
  return function(x) {
    return x + n;
  };
}
let add5 = makeAdder(5);
console.log(add5(10));

function counter() {
  let count = 0;
  return function() {
    count++;
    return count;
  };
}
let next = counter();
console.log(next());
console.log(next());
