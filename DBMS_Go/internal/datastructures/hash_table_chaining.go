package datastructures

import (
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"strings"
)

type KV struct {
	Key   string
	Value string
}

type HashTableChaining struct {
	table    [][]KV
	capacity int
}

func NewHashTableChaining(cap int) *HashTableChaining {
	if cap <= 0 {
		cap = 16
	}
	return &HashTableChaining{
		table:    make([][]KV, cap),
		capacity: cap,
	}
}

func (ht *HashTableChaining) manualHash(key string) int {
	var hash uint64 = 5381
	for _, c := range key {
		hash = ((hash << 5) + hash) + uint64(c)
	}
	return int(hash % uint64(ht.capacity))
}

func (ht *HashTableChaining) Put(key, value string) {
	idx := ht.manualHash(key)
	for i, kv := range ht.table[idx] {
		if kv.Key == key {
			ht.table[idx][i].Value = value
			return
		}
	}
	ht.table[idx] = append(ht.table[idx], KV{Key: key, Value: value})
}

func (ht *HashTableChaining) Get(key string) (string, error) {
	idx := ht.manualHash(key)
	for _, kv := range ht.table[idx] {
		if kv.Key == key {
			return kv.Value, nil
		}
	}
	return "", errors.New("Key not found")
}

func (ht *HashTableChaining) Remove(key string) {
	idx := ht.manualHash(key)
	for i, kv := range ht.table[idx] {
		if kv.Key == key {
			// Remove element
			ht.table[idx] = append(ht.table[idx][:i], ht.table[idx][i+1:]...)
			return
		}
	}
}

func (ht *HashTableChaining) Serialize() string {
	var sb strings.Builder
	first := true
	for _, bucket := range ht.table {
		for _, kv := range bucket {
			if !first {
				sb.WriteString(" ")
			}
			sb.WriteString(fmt.Sprintf("%s:%s", kv.Key, kv.Value))
			first = false
		}
	}
	return sb.String()
}

func (ht *HashTableChaining) Deserialize(str string) {
	// Clear table
	ht.table = make([][]KV, ht.capacity)
	if str == "" {
		return
	}
	pairs := strings.Split(str, " ")
	for _, p := range pairs {
		kv := strings.SplitN(p, ":", 2)
		if len(kv) == 2 {
			ht.Put(kv[0], kv[1])
		}
	}
}

func (ht *HashTableChaining) SerializeBinary(w io.Writer) error {
	totalElements := int64(0)
	for _, bucket := range ht.table {
		totalElements += int64(len(bucket))
	}
	if err := binary.Write(w, binary.LittleEndian, totalElements); err != nil {
		return err
	}

	for _, bucket := range ht.table {
		for _, kv := range bucket {
			keyLen := int64(len(kv.Key))
			if err := binary.Write(w, binary.LittleEndian, keyLen); err != nil {
				return err
			}
			if _, err := w.Write([]byte(kv.Key)); err != nil {
				return err
			}

			valLen := int64(len(kv.Value))
			if err := binary.Write(w, binary.LittleEndian, valLen); err != nil {
				return err
			}
			if _, err := w.Write([]byte(kv.Value)); err != nil {
				return err
			}
		}
	}
	return nil
}

func (ht *HashTableChaining) DeserializeBinary(r io.Reader) error {
	ht.table = make([][]KV, ht.capacity)
	var totalElements int64
	if err := binary.Read(r, binary.LittleEndian, &totalElements); err != nil {
		return err
	}

	for i := int64(0); i < totalElements; i++ {
		var keyLen int64
		if err := binary.Read(r, binary.LittleEndian, &keyLen); err != nil {
			return err
		}
		keyBuf := make([]byte, keyLen)
		if _, err := io.ReadFull(r, keyBuf); err != nil {
			return err
		}
		key := string(keyBuf)

		var valLen int64
		if err := binary.Read(r, binary.LittleEndian, &valLen); err != nil {
			return err
		}
		valBuf := make([]byte, valLen)
		if _, err := io.ReadFull(r, valBuf); err != nil {
			return err
		}
		val := string(valBuf)

		ht.Put(key, val)
	}
	return nil
}
