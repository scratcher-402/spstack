# spstack
Библиотека для структуры данных стек

## Возможности
- Поддержка произвольных типов (тип задается макросом `STACK_ELEMENT_T`)
- Автоматическая реаллокация при переполнении
- Автоматическая верификация структуры стека (включается макросом `SP_STACK_ALWAYS_VALIDATE`)
- Канареечная защита для структуры стека и данных
- Встроенный санитайзер, проверяющий, был ли освобождён стек

## Использование
Библиотека поставляется как один заголовочный файл `stack.h`.
Перед использованием библиотеки нужно собрать звависимости:
```bash
# загрузить зависимости (если не были загружены ранее)
git submodule update --init --recursive 
# собрать их
make
```

## Методы
```c
int stack_new(Stack** stkp, size_t capacity, size_t max_capacity);
```
Создать новый экземпляр стека размера `capacity` и максимального размера `max_capacity`.

```c
int stack_empty(Stack* stk);
```
Проверить, является ли стек пустым.

```c
int stack_push(Stack* stk, Stack_element_t el);
```
Добавить элемент в конец стека. В случае переполнения возвращает `STACK_ERR_OVERFLOW`.

```c
int stack_pop(Stack* stk, Stack_element_t* el);
```
Удалить элемент из вершины стека и получить его. Если стек пустой, возвращается `STACK_ERR_EMPTY`.

```c
void stack_print_info(Stack* stk);
```
Распечатать информацию о стеке.

```c
void stack_validate(Stack* stk);
```
Запустить верификатор вручную.

```c
void stack_free(Stack** stkp);
```
Освободить стек.

## Пример
```c
#include <stdio.h>

#define Stack_element_t int
#define SP_STACK_IMPLEMENTATION
#define SP_STACK_ALWAYS_VALIDATE // Включить верификатор
#include "stack.h"

int main() {
    // Создаем стек
    Stack* stk = NULL;
    stack_new(&stk, 10, 1000);
    
    // Добавляем элементы на стек
    for (size_t i = 0; i < 10; i++) {
        stack_push(stk, i);
    }
    
    // Берём элементы со стека и печатаем
    while (!stack_empty(stk)) {
        int elem;
        stack_pop(stk, &elem);
        printf("%d", elem);
    }
    putchar('\n');
    
    // Освобождаем стек
    stack_free(&stk);
    
    return 0;
}
```
