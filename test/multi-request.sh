for i in $(seq 5200); do
  curl -s -o /dev/null -w '%{http_code}\n' 'localhost:3001' -H 'Content-length: alive' &
done
wait
