let sum = 0;
let i = 1;
while (i <= 3) {
  sum += i;
  i++;
}
console.log(sum);

let j = 0;
do {
  j++;
} while (j < 3);
console.log(j);

for (let k = 0; k < 3; k++) {
  if (k === 1) continue;
  console.log(k);
}
